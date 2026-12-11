<?php
/**
 * @brief PerpetualCalendar input.
 * <br /> Display a calendar, and allow multiple actions on it.
 * @details Plugin / Input Engine
 * @author CaMykS Team <camyks.contact@gmail.com>
 * @version 1.0.3
 * @date Creation: Apr 2010
 * @date Modification: Dec 2026
 * @copyright 2010 - 2026 CaMykS Team
 * @note This program is distributed as is - WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

/**
 * PerpetualCalendar Input class.
 */
final class PerpetualCalendar extends Input {
    /**
     * @var integer $calendarFirstDay
     * @brief First day timestamp.
     */
    protected $calendarFirstDay;

    /**
     * @var integer $calendarLastDay
     * @brief Last day timestamp.
     */
    protected $calendarLastDay;

    /**
     * @var array $displayedItems
     * @brief Displayed items cache.
     */
    protected $displayedItems = array();

    /**
     * Class constructor.
     * @param string $path_type
     */
    public function __construct($path_type) {
        parent::__construct('PerpetualCalendar', $path_type);

        /* Override Plugin variables */
        $this->version = '1.0';
        $this->plugin_package = 'Generic';

        /* Define author information */
        $this->author_name = 'CaMykS Team';
        $this->author_mail = 'camyks.contact@gmail.com';
        $this->author_group = 'camyks.net';
    }

    /* Mark: Override Input methods */

    /**
     * Initialise input.
     * @param array $params
     * @return void
     */
    public function initialise ($params=array()) {
        global $camyks;

        /* initialise default params */
        $p = array(
            'name'=>'Calendar', // calendar id
            'theme'=>'',    // optional theme used for button display and/or style display
            'mode'=>'items', // items, selection, ...
            'buttonSource'=>'plugin', // could be theme/plugin/text
            'styleSource'=>'plugin', // could be theme/plugin
            'styleFile'=>'', // optional style file to load
            'styleCellspacing'=>0, // calendar table cell spacing
            'dateMonth'=>(int)date('n'), // default month display
            'dateYear'=>(int)date('Y'), // default year display
            'firstDayOfWeek'=>1, // first day of week: 0 (Sunday) to 6 (Saturday) or day name, default 1 (Monday)
            'enableHighlight'=>1,
            'enableJSMonthChange'=>1,
            'prevMonthLink'=>null, // previous month link url
            'nextMonthLink'=>null, // next month link url
            /* items mode */
            'items'=>array(),
            'defaultItem'=>array('title'=>'', 'class'=>0, 'hadEvents'=>0),
            'defaultEvents'=>array('overEvent'=>'', 'outEvent'=>'', 'clickEvent'=>'', 'rightClickEvent'=>''),
            'multiItem'=>array('enabled'=>0, 'title'=>'', 'class'=>'', 'hadEvents'=>0),
            /* selection mode */
            'selectionCallBack'=>'',
            'rightClickCallBack'=>'',
        );

        /* merge params */
        $this->params = array_merge($p, $params);

        /* normalise composite params and scalar types */
        $this->params['dateMonth'] = (int)$this->params['dateMonth'];
        $this->params['dateYear'] = (int)$this->params['dateYear'];
        $this->params['enableHighlight'] = (int)$this->params['enableHighlight'];
        $this->params['defaultItem'] = array_merge($p['defaultItem'], is_array($this->params['defaultItem']) ? $this->params['defaultItem'] : array());
        $this->params['defaultEvents'] = array_merge($p['defaultEvents'], is_array($this->params['defaultEvents']) ? $this->params['defaultEvents'] : array());
        $this->params['multiItem'] = array_merge($p['multiItem'], is_array($this->params['multiItem']) ? $this->params['multiItem'] : array());

        /* normalise firstDayOfWeek */
        $dayMap = array(
            'sunday' => 0, 'sun' => 0,
            'monday' => 1, 'mon' => 1,
            'tuesday' => 2, 'tue' => 2,
            'wednesday' => 3, 'wed' => 3,
            'thursday' => 4, 'thu' => 4,
            'friday' => 5, 'fri' => 5,
            'saturday' => 6, 'sat' => 6,
        );
        if (is_string($this->params['firstDayOfWeek']) and isset($dayMap[strtolower($this->params['firstDayOfWeek'])]))
            $this->params['firstDayOfWeek'] = $dayMap[strtolower($this->params['firstDayOfWeek'])];
        else
            $this->params['firstDayOfWeek'] = (((int)$this->params['firstDayOfWeek'] % 7) + 7) % 7;

        /* check month change links */
        if ($this->params['enableJSMonthChange'] == 1) {
            if (is_null($this->params['prevMonthLink']))
                $this->params['prevMonthLink'] = 'javascript:'.$this->params['name'].'.display_prevMonth();';
            if (is_null($this->params['nextMonthLink']))
                $this->params['nextMonthLink'] = 'javascript:'.$this->params['name'].'.display_nextMonth();';
        }

        /* load theme if required */
        if ($this->params['buttonSource'] == 'theme'
            or $this->params['styleSource'] == 'theme') {
            if ($this->params['theme'] != '' and isset($camyks->themes[$this->params['theme']]))
                $this->theme = &$camyks->themes[$this->params['theme']];
            else
                $this->theme = &$camyks->themes[$camyks->get_confValue('site_default_theme')];
        }

        /* insert style file if required */
        if ($this->params['styleSource'] == 'theme') {
            if ($this->params['styleFile'] != '')
                $this->theme->add_styleFile($this->params['styleFile']);
        } else {
            if ($this->params['styleFile'] != '')
                $this->add_styleFile($this->params['styleFile']);
            else
                $this->add_styleFile('perpetualcalendar.css');
        }

        /* date check */
        $this->calendarFirstDay = mktime(0, 0, 0, $this->params['dateMonth'], 1, $this->params['dateYear']);
        $this->calendarLastDay = mktime(23, 59, 59, $this->params['dateMonth']+1, 0, $this->params['dateYear']);

        /* load scripts */
        $this->add_JSFile('PerpetualCalendar.js');
        $this->add_JSScript('var '.$this->params['name'].' = new PerpetualCalendar("'.addslashes($this->params['name']).'");');
        $this->add_JSLoadScript($this->params['name'].'.initialise();');
        $this->add_JSScript($this->params['name'].'.set_param("mode", "'.addslashes($this->params['mode']).'");');
        $this->add_JSScript($this->params['name'].'.set_param("dateMonth", '.($this->params['dateMonth']-1).');');
        $this->add_JSScript($this->params['name'].'.set_param("dateYear", '.$this->params['dateYear'].');');
        $this->add_JSScript($this->params['name'].'.set_param("firstDayOfWeek", '.$this->params['firstDayOfWeek'].');');
        $this->add_JSScript($this->params['name'].'.set_param("enableHighlight", '.$this->params['enableHighlight'].');');

        /* set default item script */
        $items = array();
        foreach ($this->params['defaultItem'] as $name => $value) {
            if ($name == 'date')
                $items[] = '"'.addslashes($name).'":'.((int)$value * 1000);
            elseif (is_string($value))
                $items[] = '"'.addslashes($name).'":"'.addslashes($value).'"';
            elseif (is_bool($value))
                $items[] = '"'.addslashes($name).'":'.($value ? 1 : 0);
            elseif (is_numeric($value))
                $items[] = '"'.addslashes($name).'":'.$value;
        }
        $this->add_JSScript($this->params['name'].'.set_param("defaultItem", {'.implode(', ', $items).'});');

        /* set default events script */
        $items = array();
        foreach ($this->params['defaultEvents'] as $name => $value) {
            if (is_string($value))
                $items[] = '"'.addslashes($name).'":"'.addslashes($value).'"';
            elseif (is_numeric($value))
                $items[] = '"'.addslashes($name).'":'.$value;
        }
        $this->add_JSScript($this->params['name'].'.set_param("defaultEvents", {'.implode(', ', $items).'});');

        if ($this->params['mode'] == 'items') {
            /* set multi item script */
            $items = array();
            foreach ($this->params['multiItem'] as $name => $value) {
                if (is_string($value))
                    $items[] = '"'.addslashes($name).'":"'.addslashes($value).'"';
                elseif (is_bool($value))
                    $items[] = '"'.addslashes($name).'":'.($value ? 1 : 0);
                elseif (is_numeric($value))
                    $items[] = '"'.addslashes($name).'":'.$value;
            }
            $this->add_JSScript($this->params['name'].'.set_param("multiItem", {'.implode(', ', $items).'});');
        }

        if ($this->params['mode'] == 'selection' or $this->params['selectionCallBack'] != '') {
            /* selection callback */
            $this->add_JSScript($this->params['name'].'.set_param("selectionCallBack", "'.addslashes($this->params['selectionCallBack']).'");');
        }

        if ($this->params['rightClickCallBack'] != '') {
            /* right click callback */
            $this->add_JSScript($this->params['name'].'.set_param("rightClickCallBack", "'.addslashes($this->params['rightClickCallBack']).'");');
        }

        /* add scripts locales */
        $this->add_JSScript($this->params['name'].'.set_locale("monday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 5, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("tuesday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 6, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("wednesday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 7, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("thursday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 8, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("friday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 9, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("saturday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 10, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("sunday", "'.addslashes(ucfirst(date_strftime('%A', mktime(12, 0, 0, 4, 11, 2010)))).'");');

        $this->add_JSScript($this->params['name'].'.set_locale("january", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 1, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("february", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 2, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("march", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 3, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("april", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 4, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("may", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 5, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("june", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 6, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("july", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 7, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("august", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 8, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("september", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 9, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("october", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 10, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("november", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 11, 1, 2010)))).'");');
        $this->add_JSScript($this->params['name'].'.set_locale("december", "'.addslashes(ucfirst(date_strftime('%B', mktime(12, 0, 0, 12, 1, 2010)))).'");');

        $this->displayedItems = array();

        /* add items */
        foreach ($this->params['items'] as $id => $item) {
            if (!is_array($item) or !isset($item['date']))
                continue;

            $jsi = $this->params['name'].'.set_item({';
            $items = array();
            foreach ($item as $name => $value) {
                if ($name == 'date')
                    $items[] = '"'.addslashes($name).'":'.((int)$value * 1000);
                elseif (is_string($value))
                    $items[] = '"'.addslashes($name).'":"'.addslashes($value).'"';
                elseif (is_bool($value))
                    $items[] = '"'.addslashes($name).'":'.($value ? 1 : 0);
                elseif (is_numeric($value))
                    $items[] = '"'.addslashes($name).'":'.$value;
            }

            $jsi .= implode(',', $items).'});';
            $this->add_JSScript($jsi);

            /* back up item days */
            $itemDate = (int)$item['date'];
            if ((int)date('n', $itemDate) == $this->params['dateMonth']
                 and (int)date('Y', $itemDate) == $this->params['dateYear']) {
                 $itemDay = (int)date('j', $itemDate);
                 if (!isset($this->displayedItems[$itemDay]))
                     $this->displayedItems[$itemDay] = array();
                 $this->displayedItems[$itemDay][] = $id;
             }
        }

        /* generic Input initialisation */
        parent::initialise();
    }

    /* Mark: Specific tool methods */

    /**
     * Return button url.
     * @param string $button
     * @param string $link
     * @return string
     */
    protected function get_buttonDisplay($button='', $link='') {
        $str = '';
        if ($this->params['buttonSource'] == 'text') {
            $str .= '<a href="'.$link.'" class="textual">';
            if ($button == 'left')
                $str .= '&lt;';
            elseif($button == 'right')
                $str .= '&gt;';
            $str .= '</a>';
        } else {
            $str .= '<a href="'.$link.'" class="img">';
            $str .= '<img alt="" border="0" src="';

            if ($this->params['buttonSource'] == 'theme') {
                $str .= $this->theme->get_pictURL($button, 12, 'std');
                $str .= '" onmouseover="this.src=\'';
                $str .= $this->theme->get_pictURL($button, 12, 'ovr');
                $str .= '\';" onmouseout="this.src=\'';
                $str .= $this->theme->get_pictURL($button, 12, 'std');
            } elseif ($this->params['buttonSource'] == 'plugin') {
                $str .= $this->get_fileURL('img/button_'.$button.'.gif');
                $str .= '" onmouseover="this.src=\'';
                $str .= $this->get_fileURL('img/button_'.$button.'_r.gif');
                $str .= '\';" onmouseout="this.src=\'';
                $str .= $this->get_fileURL('img/button_'.$button.'.gif');
            }
            $str .= '\';" />';
        }
        return $str;
    }
}
?>
