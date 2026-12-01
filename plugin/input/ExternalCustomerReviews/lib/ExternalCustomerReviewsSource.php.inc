<?php
/**
 * @brief ExternalCustomerReviews input, abstract source base class.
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
 * ExternalCustomerReviewsSource abstract class.
 */
abstract class ExternalCustomerReviewsSource {
    /**
     * @var string $lastError
     * @brief Last error message encountered during API retrieval.
     */
    protected $lastError = '';

    /**
     * Execute reviews retrieval from external API.
     * @param array $params
     * @return mixed
     */
    abstract public function execute($params);

    /**
     * Return last error message.
     * @return string
     */
    public function get_lastError() {
        return $this->lastError;
    }

    /**
     * Record an error message and log it via CaMykS logger when available.
     * @param string $message
     * @return void
     */
    protected function log_error($message) {
        global $camyks;
        $this->lastError = (string)$message;
        if (isset($camyks) and is_object($camyks) and method_exists($camyks, 'log')) {
            $camyks->log('Errors', get_class($this), $this->lastError);
        }
    }

    /**
     * Perform HTTP GET request and decode JSON response.
     * Captures HTTP 4xx/5xx bodies so API errors can be logged clearly.
     * @param string $url
     * @param array $headers
     * @param integer $timeout
     * @return mixed
     */
    protected function request_json($url, $headers=array(), $timeout=15) {
        global $camyks;

        $this->lastError = '';

        /* Build default headers */
        $defaultHeaders = array(
            'Accept' => 'application/json',
        );
        $headers = array_merge($defaultHeaders, $headers);

        /* Format headers as string */
        $headerLines = array();
        foreach ($headers as $name => $value) {
            $headerLines[] = $name.': '.$value;
        }
        $headerString = implode("\r\n", $headerLines)."\r\n";

        /* Prepare HTTP stream context with ignore_errors to read 4xx/5xx JSON payloads */
        $userAgent = (isset($camyks) and is_object($camyks) and method_exists($camyks, 'get_confValue'))
            ? $camyks->get_confValue('UserAgent')
            : 'CaMykS';

        $context = stream_context_create(array(
            'http' => array(
                'method'        => 'GET',
                'header'        => $headerString,
                'user_agent'    => $userAgent,
                'timeout'       => $timeout,
                'ignore_errors' => true,
            ),
        ));

        /* Execute HTTP request */
        $result = @file_get_contents($url, false, $context);

        /* Read HTTP status code */
        $statusCode = 0;
        $responseHeaders = function_exists('http_get_last_response_headers')
            ? http_get_last_response_headers()
            : (isset($http_response_header) ? $http_response_header : array());
        if (is_array($responseHeaders)) {
            foreach ($responseHeaders as $line) {
                if (preg_match('{HTTP\/\S*\s(\d{3})}', $line, $matches)) {
                    $statusCode = (int)$matches[1];
                }
            }
        }

        /* Check transport failure */
        if ($result === false or strlen(trim($result)) == 0) {
            $this->log_error('Empty response or network error (HTTP '.$statusCode.').');
            return false;
        }

        /* Decode JSON */
        $data = json_decode($result, true);
        if (json_last_error() !== JSON_ERROR_NONE or !is_array($data)) {
            $this->log_error('Invalid JSON response (HTTP '.$statusCode.'): '.substr(trim($result), 0, 200));
            return false;
        }

        /* Log HTTP error statuses while still returning decoded payload or false */
        if ($statusCode >= 400) {
            $apiMessage = '';
            if (isset($data['error']['message']))
                $apiMessage = $data['error']['message'];
            elseif (isset($data['error_message']))
                $apiMessage = $data['error_message'];
            elseif (isset($data['message']))
                $apiMessage = $data['message'];
            elseif (isset($data['error']) and is_string($data['error']))
                $apiMessage = $data['error'];

            $this->log_error('HTTP '.$statusCode.($apiMessage !== '' ? ' - '.$apiMessage : ''));
            return false;
        }

        return $data;
    }

    /**
     * Return standardized result structure.
     * @param string $source
     * @param string $sourceTitle
     * @param array $data
     * @return array
     */
    protected function build_result($source, $sourceTitle, $data=array()) {
        return array_merge(array(
            'source'        => $source,
            'sourceTitle'   => $sourceTitle,
            'placeName'     => '',
            'placeURL'      => '',
            'rating'        => 0.0,
            'maxRating'     => 5,
            'totalReviews'  => 0,
            'reviews'       => array(),
        ), $data);
    }

    /**
     * Return standardized review item structure.
     * @param array $review
     * @return array
     */
    protected function build_reviewItem($review=array()) {
        return array_merge(array(
            'id'            => '',
            'authorName'    => '',
            'authorAvatar'  => '',
            'authorURL'     => '',
            'rating'        => 5.0,
            'date'          => 0,
            'dateText'      => '',
            'title'         => '',
            'text'          => '',
            'language'      => '',
            'reviewURL'     => '',
        ), $review);
    }
}
?>
