<?php
/**
 * @brief PerpetualCalendar input, main layout.
 * @details Plugin / Input layout
 * @author CaMykS Team <camyks.contact@gmail.com>
 * @version 1.0.2
 * @date Creation: Apr 2010
 * @date Modification: Dec 2026
 * @copyright 2010 - 2026 CaMykS Team
 * @note This program is distributed as is - WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * @cond Exclude
 */
$cnt = 0;
$line = 0;
$firstDayOfWeek = (int)$this->params['firstDayOfWeek'];
$startOffset = ((int)date('w', $this->calendarFirstDay) - $firstDayOfWeek + 7) % 7;

if ($this->params['enableHighlight'] == 1) {
    $over = 'this.className=\'cell%sOver\';';
    $out = 'this.className=\'cell%s\';';
} else {
    $over = '';
    $out = '';
}
?>
<table cellspacing="<?= $this->params['styleCellspacing']; ?>" cellpadding="0" class="perpetualCalendar">
    <tbody id="<?= $this->params['name']; ?>Object">
        <tr>
            <td class="cellLink">
                <?= $this->get_buttonDisplay('left', $this->params['prevMonthLink']); ?>
            </td>

            <td colspan="5" class="cellDate" id="<?= $this->params['name']; ?>Date"><?= ucfirst(date_strftime('%B %Y', $this->calendarFirstDay)); ?></td>

            <td class="cellLink">
                <?= $this->get_buttonDisplay('right', $this->params['nextMonthLink']); ?>
            </td>
        </tr>

        <tr>
            <?php for ($i=0; $i<7; $i++) : ?>
                <?php $dayLabel = date_strftime('%a', mktime(12, 0, 0, 4, 25 + $firstDayOfWeek + $i, 2010)); ?>
                <td class="cellDay"><?= function_exists('mb_substr') ? mb_strtoupper(mb_substr($dayLabel, 0, 1, 'UTF-8'), 'UTF-8') : strtoupper(substr($dayLabel, 0, 1)); ?></td>
            <?php endfor; ?>
        </tr>

        <?php if ($startOffset > 0) : ?>
        <tr id="<?= $this->params['name']; ?>Line<?= $line++; ?>">
            <?php for ($i=0; $i<$startOffset; $i++) : ?>
                <td class="cellOut"> &nbsp; </td>
                <?php $cnt++; ?>
            <?php endfor; ?>
        <?php endif; ?>

        <?php for ($day=1; $day<=date('j', $this->calendarLastDay); $day++) : ?>
            <?php if ($cnt == 0) : ?>
                <tr id="<?= $this->params['name']; ?>Line<?= $line++; ?>">
            <?php endif; ?>

            <?php if (isset($this->displayedItems[$day])) : ?>
                <?php if (count($this->displayedItems[$day]) > 1 and $this->params['multiItem']['enabled'] == 1) : ?>
                    <?php $item = $this->params['multiItem']; ?>
                <?php else : ?>
                    <?php $item = $this->params['items'][$this->displayedItems[$day][0]]; ?>
                <?php endif; ?>
            <?php else : ?>
                <?php $item = $this->params['defaultItem']; ?>
            <?php endif; ?>

            <?php
            $itemClass = (isset($item['class']) and $item['class'] !== '') ? $item['class'] : 0;
            $itemTitle = (isset($item['title']) and $item['title'] != '') ? $item['title'] : '';
            $clickJs = '';
            $rightClickJs = '';
            $overJs = '';
            $outJs = '';

            if (!isset($item['hadEvents']) or $item['hadEvents'] == 1) {
                if (isset($item['clickEvent']) and $item['clickEvent'] != '')
                    $clickJs = $item['clickEvent'].'('.$day.');';
                elseif ($this->params['defaultEvents']['clickEvent'] != '')
                    $clickJs = $this->params['defaultEvents']['clickEvent'].'('.$day.');';
                elseif ($this->params['selectionCallBack'] != '')
                    $clickJs = $this->params['selectionCallBack'].'('.$this->params['dateYear'].', '.$this->params['dateMonth'].', '.$day.');';

                if (isset($item['rightClickEvent']) and $item['rightClickEvent'] != '')
                    $rightClickJs = 'if ('.$item['rightClickEvent'].'('.$day.', event) !== true) return false;';
                elseif ($this->params['defaultEvents']['rightClickEvent'] != '')
                    $rightClickJs = 'if ('.$this->params['defaultEvents']['rightClickEvent'].'('.$day.', event) !== true) return false;';
                elseif ($this->params['rightClickCallBack'] != '')
                    $rightClickJs = 'if ('.$this->params['rightClickCallBack'].'('.$this->params['dateYear'].', '.$this->params['dateMonth'].', '.$day.', event) !== true) return false;';

                if ($over != '')
                    $overJs = vsprintf($over, array($itemClass));
                if (isset($item['overEvent']) and $item['overEvent'] != '')
                    $overJs .= $item['overEvent'].'('.$day.');';
                elseif ($this->params['defaultEvents']['overEvent'] != '')
                    $overJs .= $this->params['defaultEvents']['overEvent'].'('.$day.');';

                if ($out != '')
                    $outJs = vsprintf($out, array($itemClass));
                if (isset($item['outEvent']) and $item['outEvent'] != '')
                    $outJs .= $item['outEvent'].'('.$day.');';
                elseif ($this->params['defaultEvents']['outEvent'] != '')
                    $outJs .= $this->params['defaultEvents']['outEvent'].'('.$day.');';
            } elseif ($this->params['selectionCallBack'] != '' or $this->params['rightClickCallBack'] != '') {
                if ($this->params['selectionCallBack'] != '')
                    $clickJs = $this->params['selectionCallBack'].'('.$this->params['dateYear'].', '.$this->params['dateMonth'].', '.$day.');';
                if ($this->params['rightClickCallBack'] != '')
                    $rightClickJs = 'if ('.$this->params['rightClickCallBack'].'('.$this->params['dateYear'].', '.$this->params['dateMonth'].', '.$day.', event) !== true) return false;';
                if ($over != '')
                    $overJs = vsprintf($over, array($itemClass));
                if ($out != '')
                    $outJs = vsprintf($out, array($itemClass));
            }
            ?>

            <td id="<?= $this->params['name'].'Cell'.$day; ?>" class="cell<?= $itemClass; ?>"<?php if ($itemTitle != '') : ?> title="<?= htmlspecialchars($itemTitle, ENT_QUOTES, 'UTF-8'); ?>"<?php endif; ?><?php if ($overJs != '') : ?> onmouseover="<?= $overJs; ?>"<?php endif; ?><?php if ($outJs != '') : ?> onmouseout="<?= $outJs; ?>"<?php endif; ?><?php if ($clickJs != '') : ?> onclick="<?= $clickJs; ?>"<?php endif; ?><?php if ($rightClickJs != '') : ?> oncontextmenu="<?= $rightClickJs; ?>"<?php endif; ?>><?= $day; ?></td>

        <?php if (++$cnt == 7) : ?>
            <?php $cnt = 0; ?>
            </tr>
        <?php endif; ?>
    <?php endfor; ?>

    <?php if ($cnt > 0) : ?>
        <?php for ($i=$cnt; $i<7; $i++) : ?>
            <td class="cellOut"> &nbsp; </td>
        <?php endfor; ?>
        </tr>
    <?php endif; ?>

    </tbody>
</table>
<?php
/**
 * @endcond Exclude
 */
?>
