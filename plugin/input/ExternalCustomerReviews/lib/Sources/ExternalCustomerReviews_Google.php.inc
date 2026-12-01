<?php
/**
 * @brief ExternalCustomerReviews input, Google Places service connector.
 * @details Plugin / Input Library
 * @author CaMykS Team <camyks.contact@gmail.com>
 * @version 1.0.1
 * @date Creation: Oct 2026
 * @date Modification: Dec 2026
 * @copyright 2026 CaMykS Team
 * @note This program is distributed as is - WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

/**
 * ExternalCustomerReviews_Google class.
 */
final class ExternalCustomerReviews_Google extends ExternalCustomerReviewsSource {
    /**
     * Execute Google Places reviews retrieval.
     * @param array $params
     * @return mixed
     */
    public function execute($params) {
        /* Check required credentials */
        if (empty($params['google_apiKey']) or empty($params['google_placeId']))
            return false;

        $apiKey = trim($params['google_apiKey']);
        $placeId = trim($params['google_placeId']);
        $lang = !empty($params['language']) ? $params['language'] : 'fr';

        /* Query Google Places API (New v1) */
        return $this->execute_placesV1($apiKey, $placeId, $lang);
    }

    /**
     * Query Google Places API (New v1).
     * @param string $apiKey
     * @param string $placeId
     * @param string $lang
     * @return mixed
     */
    private function execute_placesV1($apiKey, $placeId, $lang) {
        $url = 'https://places.googleapis.com/v1/places/'.urlencode($placeId).'?languageCode='.urlencode($lang);
        $headers = array(
            'X-Goog-Api-Key'    => $apiKey,
            'X-Goog-FieldMask'  => 'displayName,rating,userRatingCount,googleMapsUri,reviews',
        );

        $data = $this->request_json($url, $headers);
        if ($data === false or isset($data['error']))
            return false;

        $reviews = array();
        if (isset($data['reviews']) and is_array($data['reviews'])) {
            foreach ($data['reviews'] as $item) {
                $timestamp = isset($item['publishTime']) ? (int)strtotime($item['publishTime']) : 0;
                $reviews[] = $this->build_reviewItem(array(
                    'id'            => isset($item['name']) ? $item['name'] : '',
                    'authorName'    => isset($item['authorAttribution']['displayName']) ? $item['authorAttribution']['displayName'] : '',
                    'authorAvatar'  => isset($item['authorAttribution']['photoUri']) ? $item['authorAttribution']['photoUri'] : '',
                    'authorURL'     => isset($item['authorAttribution']['uri']) ? $item['authorAttribution']['uri'] : '',
                    'rating'        => isset($item['rating']) ? (float)$item['rating'] : 5.0,
                    'date'          => $timestamp,
                    'dateText'      => isset($item['relativePublishTimeDescription']) ? $item['relativePublishTimeDescription'] : '',
                    'title'         => '',
                    'text'          => isset($item['text']['text']) ? $item['text']['text'] : '',
                    'language'      => isset($item['text']['languageCode']) ? $item['text']['languageCode'] : $lang,
                    'reviewURL'     => isset($item['googleMapsUri']) ? $item['googleMapsUri'] : '',
                ));
            }
        }

        return $this->build_result('Google', 'Google', array(
            'placeName'     => isset($data['displayName']['text']) ? $data['displayName']['text'] : '',
            'placeURL'      => isset($data['googleMapsUri']) ? $data['googleMapsUri'] : '',
            'rating'        => isset($data['rating']) ? (float)$data['rating'] : 0.0,
            'maxRating'     => 5,
            'totalReviews'  => isset($data['userRatingCount']) ? (int)$data['userRatingCount'] : count($reviews),
            'reviews'       => $reviews,
        ));
    }
}
?>
