/**
 * @brief PerpetualCalendar Input scripts
 * @details Plugin / Input Javascripts
 * @file plugin/input/PerpetualCalendar/js/PerpetualCalendar.js
 * @author CaMykS Team
 * @version 1.0.1
 * @date Creation: Apr 2010
 * @date Modification: Dec 2026
 * @copyright 2010 - 2026 CaMykS Team
 * @note This program is distributed as is - WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 */

/* main object */
function PerpetualCalendar(name) {
  this.name = name;
  this.loaded = false;
  this.params = {};
  this.locales = {};
  this.items = {};

  /*
   * set parameter value
   * @param string name
   * @param mixed value
   * @param mixed subvalue
   * @return void
   * @access public
   */
  this.set_param = function(name, value, subvalue) {
    if (subvalue !== undefined) {
      if (!this.params[name])
        this.params[name] = {};
      this.params[name][value] = subvalue;
    } else {
      this.params[name] = value;
    }
  };

  /*
   * get parameter value
   * @param string name
   * @param string subname
   * @return mixed
   * @access public
   */
  this.get_param = function(name, subname) {
    if (subname === undefined) {
      if (this.params[name] !== undefined)
        return this.params[name];
    } else if (this.params[name] !== undefined && this.params[name][subname] !== undefined) {
      return this.params[name][subname];
    }
    return false;
  };

  /*
   * set locale value
   * @param string name
   * @param string value
   * @return void
   * @access public
   */
  this.set_locale = function(name, value) {
    this.locales[name] = value;
  };

  /*
   * get locale value
   * @param string name
   * @return void
   * @access public
   */
  this.get_locale = function(name) {
    if (this.locales[name] !== undefined)
      return this.locales[name];
    return name;
  };

  /*
   * set item value
   * @param array params
   * @return void
   * @access public
   */
  this.set_item = function(item) {
    var date, my, day, cell;
    if (item && item['date'] !== undefined) {
      date = new Date(parseInt(item['date'], 10));
      my = date.getFullYear()+'-'+date.getMonth();
      day = date.getDate();
    } else {
      return;
    }

    /* add item to item list */
    if (!this.items[my])
        this.items[my] = new Array();

    if (!this.items[my][day])
        this.items[my][day] = new Array();

    this.items[my][day][this.items[my][day].length] = item;

    /* check if master object is loaded */
    if (this.loaded == false)
      return;

    /* check if day is in displayed month */
    if (date.getMonth() != this.get_param('date').getMonth() || date.getFullYear() != this.get_param('date').getFullYear())
      return;

    /* update cell */
    cell = document.getElementById(this.name + 'Cell' + day);
    if (!cell)
      return;
    if (this.items[my][day].length > 1 && this.get_param('multiItem') && this.get_param('multiItem')['enabled'] == 1)
        this._set_cellProperties(cell, this.get_param('multiItem'), day);
    else
        this._set_cellProperties(cell, item, day);
  };

  /*
   * remove items from params
   * @param Date date
   * @param Integer day
   * @return boolean success
   * @access public
   */
  this.remove_items = function(date, day) {
      var my = date.getFullYear()+'-'+date.getMonth();

      if (day === undefined)
          this.items[my] = new Array();
      else if (this.items[my])
          this.items[my][day] = new Array();
  };

  /*
   * get item value
   * @param Date date
   * @param Integer day
   * @return mixed
   * @access public
   */
  this.get_item = function(date, day) {
    var my = date.getFullYear()+'-'+date.getMonth();
    if (day === undefined)
      day = date.getDate();

    if (this.items[my] && this.items[my][day] && this.items[my][day].length > 0)
      return this.items[my][day][0];
    return false;
  };

  /*
   * get items value
   * @param Date date
   * @param Integer day
   * @return mixed
   * @access public
   */
  this.get_items = function(date, day) {
    var my = date.getFullYear()+'-'+date.getMonth();
    if (day === undefined)
      day = date.getDate();

    if (this.items[my] && this.items[my][day] && this.items[my][day].length > 0)
      return this.items[my][day];
    return false;
  };

  /*
   * initialise object
   * @return void
   * @access public
   */
  this.initialise = function() {

    /* check calendar DOM element */
    if (document.getElementById(this.name+'Object')) {
      this.set_param('calendarObject', document.getElementById(this.name+'Object'));
      this.set_param('calendarDate', document.getElementById(this.name+'Date'));
    } else
      return;

    /* save plateform */
    this.set_param('plateform', navigator.userAgent.toLowerCase().indexOf('msie')==-1 ? 'other':'ie');

    /* build month list */
    this.set_param('monthes', new Array('january', 'february', 'march', 'april', 'may', 'june', 'july', 'august', 'september', 'october', 'november', 'december'));

    /* build day list */
    this.set_param('days', new Array('monday', 'tuesday', 'wednesday', 'thursday', 'friday', 'saturday', 'sunday'));

    /* define default date */
    var now = new Date();
    var year = (this.get_param('dateYear') !== false) ? parseInt(this.get_param('dateYear'), 10) : now.getFullYear();
    var month = (this.get_param('dateMonth') !== false) ? parseInt(this.get_param('dateMonth'), 10) : now.getMonth();
    var d = new Date(year, month, 1, 12, 0, 0);
    this.set_param('date', d);

    /* set calendar as loaded */
    this.loaded = true;
  };

  /*
   * display next month
   * @return void
   * @access public
   */
  this.display_nextMonth = function() {
    /* update date */
    var cur = this.get_param('date');
    var d = new Date(cur.getFullYear(), cur.getMonth() + 1, 1, 12, 0, 0);
    this.set_param('date', d);

    /* update calendar display */
    this._update_calendarBody();
  };

  /*
   * display previous month
   * @return void
   * @access public
   */
  this.display_prevMonth = function() {
    /* update date */
    var cur = this.get_param('date');
    var d = new Date(cur.getFullYear(), cur.getMonth() - 1, 1, 12, 0, 0);
    this.set_param('date', d);

    /* update calendar display */
    this._update_calendarBody();
  };

  /*
   * display given month
   * @param int month
   * @param int year
   * @return void
   * @access public
   */
  this.display_month = function(month, year) {
    /* update date */
    var cur = this.get_param('date');
    var targetYear = year ? parseInt(year, 10) : cur.getFullYear();
    var targetMonth = (month !== undefined && month >= 0) ? parseInt(month, 10) : cur.getMonth();
    var d = new Date(targetYear, targetMonth, 1, 12, 0, 0);
    this.set_param('date', d);

    /* update calendar display */
    this._update_calendarBody();
  };

  /*
   * return current display date
   * @return date
   * @access public
   */
  this.get_displayedDate = function() {
    return this.get_param('date');
  };

  /*
   * get item from day
   * @param integer day
   * @return item
   * @access private
   */
  this.get_itemFromDay = function(day) {
    var date = this.get_param('date');
    return this.get_item(date, day);
  };

  /*
   * get item from day
   * @param integer day
   * @return item
   * @access private
   */
  this.get_itemsFromDay = function(day) {
    var date = this.get_param('date');
    return this.get_items(date, day);
  };

  /*
   * update calendar body
   * @return void
   * @access private
   */
  this._update_calendarBody = function() {
    var i = 0;
    var line = 0;
    var l, c, day, items;
    var firstDayOfWeek = (this.get_param('firstDayOfWeek') !== false) ? (((parseInt(this.get_param('firstDayOfWeek'), 10) % 7) + 7) % 7) : 1;

    /* clear body */
    while (document.getElementById(this.name+'Line'+i)) {
      this.get_param('calendarObject').removeChild(document.getElementById(this.name+'Line'+(i++)));
    }

    /* get date to display */
    var cur = this.get_param('date');
    var date = new Date(cur.getFullYear(), cur.getMonth(), 1, 12, 0, 0);

    /* update month & year display */
    this.get_param('calendarDate').innerHTML = this.get_locale(this.get_param('monthes', date.getMonth())) + ' ' + date.getFullYear();

    /* build first line */
    var startOffset = (date.getDay() - firstDayOfWeek + 7) % 7;
    if (startOffset > 0) {
      l = document.createElement('tr');
      l.id = this.name + 'Line' + (line++);
      this.get_param('calendarObject').appendChild(l);

      /* add empty days ending last month */
      for (i = 0; i < startOffset; i++) {
        c = document.createElement('td');
        c.className = 'cellOut';
        c.innerHTML = ' &nbsp; ';
        l.appendChild(c);
      }
    }

    /* add month days */
    while (date.getMonth() == cur.getMonth()) {
      /* check for a new line */
      if (date.getDay() == firstDayOfWeek) {
        l = document.createElement('tr');
        l.id = this.name + 'Line' + (line++);
        this.get_param('calendarObject').appendChild(l);
      }

      /* get day */
      day = date.getDate();

      /* build cell */
      c = document.createElement('td');
      c.id = this.name + 'Cell' + day;

      /* get day items */
      items = this.get_items(date);

      /* check item list */
      if (items != false) {
        if (items.length > 1 && this.get_param('multiItem') && this.get_param('multiItem')['enabled'] == 1)
          this._set_cellProperties(c, this.get_param('multiItem'), day);
        else
          this._set_cellProperties(c, items[0], day);
      } else {
        this._set_cellProperties(c, this.get_param('defaultItem'), day);
      }
      c.innerHTML = day;
      l.appendChild(c);

      /* update date value */
      date = new Date(date.getFullYear(), date.getMonth(), day + 1, 12, 0, 0);
    }

    /* add empty days starting next month */
    var endOffset = (date.getDay() - firstDayOfWeek + 7) % 7;
    if (endOffset > 0) {
      for (i = endOffset; i < 7; i++) {
        c = document.createElement('td');
        c.className = 'cellOut';
        c.innerHTML = ' &nbsp; ';
        l.appendChild(c);
      }
    }
  };

  /*
   * set cell properties
   * @param DOMElement cell
   * @param array item
   * @param integer day
   * @return void
   * @access private
   */
  this._set_cellProperties = function(cell, item, day) {
    if (!item)
      item = {'title': '', 'class': 0, 'hadEvents': 0};

    var itemClass = (item['class'] !== undefined && item['class'] !== '') ? item['class'] : 0;
    cell.className = 'cell' + itemClass;

    if (item['title'] && item['title'] != '')
      cell.title = item['title'];
    else
      cell.removeAttribute('title');

    var click = '';
    var rightClick = '';
    var over = '';
    var out = '';

    if (item['hadEvents'] === undefined || item['hadEvents'] == 1) {
      /* check mouse click event */
      if (item['clickEvent'] && item['clickEvent'] != '')
        click = item['clickEvent'] + '(' + day + ');';
      else if (this.get_param('defaultEvents', 'clickEvent'))
        click = this.get_param('defaultEvents', 'clickEvent') + '(' + day + ');';
      else if (this.get_param('selectionCallBack'))
        click = this.get_param('selectionCallBack') + '(' + this.get_param('date').getFullYear() + ', ' + (this.get_param('date').getMonth() + 1) + ', ' + day + ');';

      /* check mouse right click event */
      if (item['rightClickEvent'] && item['rightClickEvent'] != '')
        rightClick = 'if (' + item['rightClickEvent'] + '(' + day + ', event) !== true) return false;';
      else if (this.get_param('defaultEvents', 'rightClickEvent'))
        rightClick = 'if (' + this.get_param('defaultEvents', 'rightClickEvent') + '(' + day + ', event) !== true) return false;';
      else if (this.get_param('rightClickCallBack'))
        rightClick = 'if (' + this.get_param('rightClickCallBack') + '(' + this.get_param('date').getFullYear() + ', ' + (this.get_param('date').getMonth() + 1) + ', ' + day + ', event) !== true) return false;';

      /* check mouse over event */
      if (this.get_param('enableHighlight') == 1)
        over = 'this.className=\'cell' + itemClass + 'Over\';';
      if (item['overEvent'] && item['overEvent'] != '')
        over += item['overEvent'] + '(' + day + ');';
      else if (this.get_param('defaultEvents', 'overEvent'))
        over += this.get_param('defaultEvents', 'overEvent') + '(' + day + ');';

      /* check mouse out event */
      if (this.get_param('enableHighlight') == 1)
        out = 'this.className=\'cell' + itemClass + '\';';
      if (item['outEvent'] && item['outEvent'] != '')
        out += item['outEvent'] + '(' + day + ');';
      else if (this.get_param('defaultEvents', 'outEvent'))
        out += this.get_param('defaultEvents', 'outEvent') + '(' + day + ');';
    } else if (this.get_param('selectionCallBack') || this.get_param('rightClickCallBack')) {
      if (this.get_param('selectionCallBack'))
        click = this.get_param('selectionCallBack') + '(' + this.get_param('date').getFullYear() + ', ' + (this.get_param('date').getMonth() + 1) + ', ' + day + ');';
      if (this.get_param('rightClickCallBack'))
        rightClick = 'if (' + this.get_param('rightClickCallBack') + '(' + this.get_param('date').getFullYear() + ', ' + (this.get_param('date').getMonth() + 1) + ', ' + day + ', event) !== true) return false;';
      if (this.get_param('enableHighlight') == 1) {
        over = 'this.className=\'cell' + itemClass + 'Over\';';
        out = 'this.className=\'cell' + itemClass + '\';';
      }
    }

    if (this.get_param('plateform') == 'ie') {
      /* add internet explorer events */
      cell.onclick = (click != '') ? new Function(click) : null;
      cell.oncontextmenu = (rightClick != '') ? new Function('event', 'event = event || window.event; ' + rightClick) : null;
      cell.onmouseover = (over != '') ? new Function(over) : null;
      cell.onmouseout = (out != '') ? new Function(out) : null;
    } else {
      /* add real navigator events */
      if (click != '')
        cell.setAttribute('onclick', click);
      else
        cell.removeAttribute('onclick');
      if (rightClick != '')
        cell.setAttribute('oncontextmenu', rightClick);
      else
        cell.removeAttribute('oncontextmenu');
      if (over != '')
        cell.setAttribute('onmouseover', over);
      else
        cell.removeAttribute('onmouseover');
      if (out != '')
        cell.setAttribute('onmouseout', out);
      else
        cell.removeAttribute('onmouseout');
    }
  };
}
