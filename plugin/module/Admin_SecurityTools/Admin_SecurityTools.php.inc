<?php
/**
 * @brief Admin_SecurityTools module.
 * <br /> Provides some security tools:
 * <br /> - IP Filter : Done
 * <br /> - BackUp : Done (based on register_shutdown_function method)
 * <br /> - Flood (POST) Control : ?
 * @details Plugin / Module Engine
 * @author CaMykS Team <camyks.contact@gmail.com>
 * @version 1.2.4
 * @date Creation: Oct 2007
 * @date Modification: Dec 2026
 * @copyright 2007 - 2026 CaMykS Team
 * @note This program is distributed as is - WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * @todo - remove cdata & cplugin folders sym links from "complete" backup
 * <br /> - fully display the page before starting a new "automatic" backup
 * <br /> - allow to cp, ftp, scp, ... automatic backups
 * <br /> - add script timeout extension as parameter into the backup config file
 */

/**
 * Admin_SecurityTools Module class.
 */
final class Admin_SecurityTools extends Module {
    /**
     * @var Object $config
     * @brief Configuration object.
     */
    protected $config;

    /**
     * @var Object $ipfilterrule
     * @brief IP filter rule object.
     */
    protected $ipfilterrule;

    /**
     * @var Object urlFilterRule
     * @brief URL filter rule object.
     */
    protected $urlFilterRule;

    /**
     * @var Object uaFilterConfig
     * @brief User agent filter rule object.
     */
    protected $uaFilterConfig;

    /**
     * @var Object backupfile
     * @brief Backup file object.
     */
    protected $backupfile;

    /**
     * @var array tools
     * @brief Security tools list.
     */
    protected $tools = array(
        'ipfilter'  => array('configure' => false),
        'urlfilter' => array('configure' => false),
        'uafilter'  => array('configure' => true),
        'backup'    => array('configure' => true),
    );

    /**
     * @var mixed $answer
     * @brief AJAX/Action answer.
     */
    protected $answer;

    /**
     * @var mixed $ipFilterRuleList
     * @brief IP filter rules list component.
     */
    protected $ipFilterRuleList;

    /**
     * @var array $ipFilterRuleListParams
     * @brief IP filter rules list parameters.
     */
    protected $ipFilterRuleListParams = array();

    /**
     * @var mixed $urlFilterRuleList
     * @brief URL filter rules list component.
     */
    protected $urlFilterRuleList;

    /**
     * @var array $urlFilterRuleListParams
     * @brief URL filter rules list parameters.
     */
    protected $urlFilterRuleListParams = array();

    /**
     * @var array $backup_methods
     * @brief Backup methods list.
     */
    protected $backup_methods = array();

    /**
     * @var array $backup_compressions
     * @brief Backup compression methods list.
     */
    protected $backup_compressions = array();

    /**
     * @var array $backup_types
     * @brief Backup types list.
     */
    protected $backup_types = array();

    /**
     * @var mixed $integrityCheckResult
     * @brief CaMykS integrity check result.
     */
    protected $integrityCheckResult;

    /**
     * @var array $ipfilterrules
     * @brief IP filter rules data.
     */
    protected $ipfilterrules = array();

    /**
     * @var array $backupfiles
     * @brief Backup files list.
     */
    protected $backupfiles = array();

    /**
     * Class constructor.
     * @param string $path_type
     */
    public function __construct($path_type) {
        global $camyks;
        parent::__construct('Admin_SecurityTools', $path_type);

        /* Override Plugin variables */
        $this->version = '1.2';
        $this->plugin_package = 'Default';

        /* Override Module variables */
        $this->type = 'admin';
        $this->admin_type = 'configuration';

        /* Define plugin author */
        $this->author_name = 'CaMykS Team';
        $this->author_mail = 'camyks.contact@gmail.com';
        $this->author_group = 'camyks.net';

        /* Load module libraries */
        $this->load_library('Admin_SecurityToolsConfig');
        $this->load_library('Admin_SecurityIPFilterRule');
        $this->load_library('Admin_SecurityURLFilterRule');
        $this->load_library('Admin_SecurityUAFilterConfig');
        $this->load_library('Admin_SecurityBackUpFile');

        /* Load library objects */
        $this->config = new Admin_SecurityToolsConfig('config', $this);
        $this->ipfilterrule = new Admin_SecurityIPFilterRule(0, $this);
        $this->urlFilterRule = new Admin_SecurityURLFilterRule(0, $this);
        $this->uaFilterConfig = new Admin_SecurityUAFilterConfig('config', $this);
        $this->backupfile = new Admin_SecurityBackUpFile(0, $this);

        /* Load configuration */
        $this->config->get();

        /* Check security */
        $this->register_asCaMykSEventHandler('onInitialise');
    }

    /* Mark: Override Module methods */

    /**
     * Install module object.
     * @return boolean success
     */
    public function install() {
        return $this->ipfilterrule->install() and $this->urlFilterRule->install()
            and $this->backupfile->install() and parent::install();
    }

    /**
     * Uninstall module object.
     * @return boolean success
     */
    public function uninstall() {
        return $this->ipfilterrule->uninstall() and $this->urlFilterRule->uninstall()
            and $this->backupfile->uninstall() and parent::uninstall();
    }

    /**
     * Update plugin.
     * @return boolean
     */
    public function update($version, $more='') {
        global $camyks;

        if (version_compare($version, '1.1', '<'))
            if (!$this->update_toVersion1_1()) return false;

        parent::update($version, $more);
    }

    /**
     * Check module installation.
     * @return boolean result
     */
    public function is_installed() {
        return $this->backupfile->is_installed();
    }

    /**
     * Returns available permissions.
     * @return void
     */
    public function get_rights() {
        global $camyks;
        $this->rights[0] = array(
            'name'      => 'read',
            'title'     => $camyks->get_translation('read'),
            'default'   => false,
        );
        $this->rights[1] = array(
            'name'      => 'config',
            'title'     => $this->get_translation('right_config'),
            'default'   => false,
        );
        $this->rights[2] = array(
            'name'      => 'ipfilter',
            'title'     => $this->get_translation('right_ipfilter'),
            'default'   => false,
        );
        $this->rights[4] = array(
            'name'      => 'urlfilter',
            'title'     => $this->get_translation('right_urlfilter'),
            'default'   => false,
        );
        $this->rights[3] = array(
            'name'      => 'backup',
            'title'     => $this->get_translation('right_backup'),
            'default'   => false,
        );
    }

    /**
     * Execute handler on CaMykS initialise.
     * @return void
     */
    public function execute_onCaMykSInitialise() {
        $this->check_security();
    }

    /**
     * Initialise module object in admin mode.
     * @return void
     */
    public function init_admin() {
        global $camyks;

        /* check read rights */
        if ($this->check_right(0) === false) {
            return $this->init_admin_accessDenied();
        }

        /* check dependancies */
        if (!isset($camyks->inputs['TabBuilder']))
            return $this->init_admin_missingPlugin('Input', 'TabBuilder');
        if (!isset($camyks->inputs['AdminItemListViewer']))
            return $this->init_admin_missingPlugin('Input', 'AdminItemListViewer');

        /* load mode */
        $this->mode = isset($_REQUEST['mode'])?$_REQUEST['mode']:'main';

        /* execute mode */
        switch ($this->mode) {
            case 'update_config':
                /* mode == update_config */
                $this->init_admin_updateConfig();
                break;
            case 'edit_ipfilter':
                /* mode == edit_ipfilter */
                $this->init_admin_editIPFilter();
                break;
            case 'save_ipfilter':
                /* mode == save_ipfilter */
                $this->init_admin_saveIPFilter();
                break;
            case 'delete_ipfilter':
                /* mode == delete_ipfilter */
                $this->init_admin_deleteIPFilter();
                break;
            case 'edit_urlFilterRule':
                /* mode == edit_urlFilterRule */
                $this->init_admin_editURLFilterRule();
                break;
            case 'save_urlFilterRule':
                /* mode == save_urlFilterRule */
                $this->init_admin_saveURLFilterRule();
                break;
            case 'delete_urlFilterRule':
                /* mode == delete_urlFilterRule */
                $this->init_admin_deleteURLFilterRule();
                break;
            case 'edit_uafilterconfig':
                /* mode == edit_uafilterconfig */
                $this->init_admin_editUAFilterConfig();
                break;
            case 'save_uafilterconfig':
                /* mode == save_uafilterconfig */
                $this->init_admin_saveUAFilterConfig();
                break;
            case 'edit_backupconfig':
                /* mode == edit_backupconfig */
                $this->init_admin_editBackUpConfig();
                break;
            case 'save_backupconfig':
                /* mode == save_backupconfig */
                $this->init_admin_saveBackUpConfig();
                break;
            case 'delete_backupfile':
                /* mode == delete_backupfile */
                $this->init_admin_deleteBackUpFile();
                break;
            case 'edit_newbackupfile':
                /* mode == edit_newbackupfile */
                $this->init_admin_editNewBackUpFile();
                break;
            case 'save_newbackupfile':
                /* mode == save_newbackupfile */
                $this->init_admin_saveNewBackUpFile();
                break;
            case 'checkCaMykSIntegrity':
                $this->init_admin_checkCaMykSIntegrity();
                break;
            case 'main':
                /* mode == main */
                $this->init_admin_main();
                break;
        }
        /* generic initialisation */
        parent::init_admin();
    }

    /**
     * Execute module object in request mode.
     * @return void
     */
    public function execute_request() {
        global $camyks;

        /* initialise camyks */
        $camyks->get_adminInit();

        /* prepare answer */
        $this->answer = new CRequestAnswer();

        /* get action to execute */
        $mode = isset($_REQUEST['mode']) ? $_REQUEST['mode'] : '';

        /* execute action */
        switch ($mode) {
            case 'checkIPAddress':
                $this->execute_request_checkIPAddress();
                break;
        }

        /* no valid action found, return failure */
        $this->answer->send_asJSON(array('status'=>'failure'));
    }

    /* Mark: Admin initialise mode sub methods */

    /*
     * Initialise module object in admin/main mode
     * @return void
     */
    private function init_admin_main() {
        global $camyks;

        /* add needed JS */
        $this->add_JSEngineFile('object/cajaxrequest.js');
        $this->add_JSFile('SecurityTools.js');
        $this->add_JSLoadScript('SecurityTools.set_param("baseURL", "'.$camyks->get_fileURL('request.php?module='.$this->name, 'absolute').'");');
        $this->add_JSLoadScript('SecurityTools.set_param("pictures", new Array());');
        $this->add_JSLoadScript('SecurityTools.initialise();');

        /* get tabs */
        $this->tabBuilder = &$camyks->inputs['TabBuilder'];
        $this->tabBuilder->add_tab(array(
            'name'  => 'Configuration',
            'title' => $this->get_translation('tabmain'),
        ));
        if ($this->help != null)
            $this->tabBuilder->add_tab(array(
                'name'  => 'help',
                'title' => $camyks->get_translation('help'),
            ));

        /* check for IP filter availability */
        if ($this->config->vars['ipfilter']) {
            /* add tab */
            $this->tabBuilder->add_tab(array(
                'name'  => 'IPFilter',
                'title' => $this->get_translation('tool_ipfilter')
            ));

            /* build newsletter tab */
            $this->load_library('Admin_SecurityIPFilterRuleListParams');
            $this->ipFilterRuleList = $camyks->get_input('AdminItemListViewer');
            $this->ipFilterRuleList->set_params($this->ipFilterRuleListParams);
            $this->ipFilterRuleList->initialise();

            /* Add scripts */
            $this->add_JSLoadScript('SecurityTools.set_param("pictures", "ip_allow", "'.$this->get_fileURL('img/enabled.gif').'");');
            $this->add_JSLoadScript('SecurityTools.set_param("pictures", "ip_deny", "'.$this->get_fileURL('img/disabled.gif').'");');
        }

        /* check for URL filter availability */
        if ($this->config->vars['urlfilter']) {
            /* add tab */
            $this->tabBuilder->add_tab(array(
                'name'  => 'URLFilter',
                'title' => $this->get_translation('tool_urlfilter')
            ));

            /* build newsletter tab */
            $this->load_library('Admin_SecurityURLFilterRuleListParams');
            $this->urlFilterRuleList = new AdminItemListViewer('camyks');
            $this->urlFilterRuleList->set_params($this->urlFilterRuleListParams);
            $this->urlFilterRuleList->initialise();
        }

        if ($this->config->vars['backup'] and $this->check_right(3)) {
            /* add tab */
            $this->tabBuilder->add_tab(array(
                'name'    => 'Backup',
                'title' => $this->get_translation('tool_backup')
           ));

            /* add needed JS for ipfilter tool */
            $this->add_JSScript('deletebackupmessage="'.string_HTML2Text($this->get_translation('backup_deletebackup')).'";');
            $this->add_JSScript('deletebackupurl="'.$this->get_adminJSLink(array('mode'=>'delete_backupfile', 'backup_id'=>'')).'";');

            /* get backup files */
            $this->get_backUpFiles();
        }

        /* Initialise tabs */
        $this->tabBuilder->initialise(array('default'=>'Configuration'));

        /* load plugin help */
        $this->get_help();
        if ($this->help) {
            $this->tabBuilder->add_tab(array(
                'name'    =>'help',
                'title' =>$camyks->get_translation('help')
           ));
        }

        /* build buttons */
        $this->buttons = array(array(
            'link'  => $camyks->get_adminLink(),
            'title' => $camyks->get_translation('back')
       ));
    }

    /*
     * Initialise module object in admin/update_config mode.
     * @return void
     */
    private function init_admin_updateConfig() {
        global $camyks;

        /* check rights */
        if ($this->check_right(1) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* get update values */
        if (isset($_REQUEST['action']) and in_array($_REQUEST['action'], array('enable', 'disable'))
                and isset($_REQUEST['item']) and isset($this->config->vars[$_REQUEST['item']])) {
            $this->config->vars[$_REQUEST['item']] = ($_REQUEST['action'] == 'enable');
            if ($this->config->save()) {
                $this->text = $this->get_translation('config_saved');
            } else {
                $this->text = $this->get_translation('config_notsaved');
            }
        } else {
            $this->text = $this->get_translation('config_notsaved');
        }

        /* update layout */
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink());
    }

    /**
     * Initialise module object in admin/edit_ipfilter mode.
     * @return void
     */
    private function init_admin_editIPFilter() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* load object */
        $this->ipfilterrule->id = isset($_REQUEST['ruleid']) ? (int)$_REQUEST['ruleid'] : 0;
        $this->ipfilterrule->get();
        $this->ipfilterrule->get_fromItems();

        /* Pre-fill fields from request parameters for new rule */
        if ($this->ipfilterrule->id == 0) {
            if (isset($_REQUEST['ipaddress']))
                $this->ipfilterrule->vars['ipaddress'] = trim($_REQUEST['ipaddress']);
            if (isset($_REQUEST['active']))
                $this->ipfilterrule->vars['active'] = (int)$_REQUEST['active'];
            if (isset($_REQUEST['permission']))
                $this->ipfilterrule->vars['permission'] = (int)$_REQUEST['permission'];
            if (isset($_REQUEST['sitemode']))
                $this->ipfilterrule->vars['sitemode'] = (int)$_REQUEST['sitemode'];
            if (isset($_REQUEST['comment']))
                $this->ipfilterrule->vars['comment'] = trim($_REQUEST['comment']);
        }

        /* get form */
        $this->init_admin_editIPFilterForm();
    }

    /*
     * Complete module object init in admin/edit_ipfilter
     * @return void
     */
    private function init_admin_editIPFilterForm() {
        global $camyks;

        /* build form */
        $this->form = new HTMLForm('edit_ipfilter', $this->get_adminLink(array('mode'=>'save_ipfilter')), 'POST');
        $this->form->set_object($this->ipfilterrule);
        $this->form->add_hidden('ruleid', $this->ipfilterrule->id);

        /* build interface title */
        $this->adminTitle = $this->title.$camyks->get_translation('formitem_separator');
        if ($this->ipfilterrule->id == 0)
            $this->adminTitle .= $this->get_translation('ipfilter_rulenew');
        else
            $this->adminTitle .= $this->get_translation('ipfilter_ruleid', $this->ipfilterrule->id);

        /* build buttons */
        $this->buttons = array(
            array(
                'link'  => $this->get_adminLink(array('openTab'=>'IPFilter')),
                'title' => $camyks->get_translation('back'),
               ),
            array(
                'link'  => $this->form->get_HTMLSubmitLink(),
                'title' => $camyks->get_translation('valid'),
            )
       );

        /* update layout */
        $this->set_selectedLayout('admin_editipfilter.html.inc');
    }

    /*
     * Initialise module object in admin/save_ipfilter mode.
     * @return void
     */
    private function init_admin_saveIPFilter() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* save rule */
        $this->ipfilterrule->id = isset($_REQUEST['ruleid']) ? (int)$_REQUEST['ruleid'] : 0;
        $this->ipfilterrule->get_fromHeader();
        if ($this->ipfilterrule->save()) {
            $this->text = $this->get_translation('rule_saved');
            $this->set_selectedLayout('admin_message.html.inc', 'camyks');
            $this->set_redirect($this->get_adminLink(array('openTab'=>'IPFilter')));
        } else {
            $this->ipfilterrule->get_fromItems();
            $this->init_admin_editIPFilterForm();
        }
    }

    /*
     * Initialise module object in admin/delete_ipfilter mode.
     * @return void
     */
    private function init_admin_deleteIPFilter() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* delete rule */
        $this->ipfilterrule->id = isset($_REQUEST['ruleid']) ? (int)$_REQUEST['ruleid'] : 0;
        if ($this->ipfilterrule->delete()) {
            $this->text = $this->get_translation('rule_deleted');
        } else {
            $this->text = $this->get_translation('rule_notdeleted');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink(array('openTab'=>'IPFilter')));
    }

    /**
     * Initialise module object in admin/edit_urlfilter mode.
     * @return void
     */
    private function init_admin_editURLFilterRule() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* load object */
        $this->urlFilterRule->id = isset($_REQUEST['ruleId']) ? (int)$_REQUEST['ruleId'] : 0;
        $this->urlFilterRule->get();
        $this->urlFilterRule->get_fromItems();

        /* get form */
        $this->init_admin_editURLFilterRuleForm();
    }

    /*
     * Complete module object init in admin/edit_urlfilter
     * @return void
     */
    private function init_admin_editURLFilterRuleForm() {
        global $camyks;

        /* build form */
        $this->form = new HTMLForm('edit_urlfilter', $this->get_adminLink(array('mode'=>'save_urlFilterRule')), 'POST');
        $this->form->set_object($this->urlFilterRule);
        $this->form->add_hidden('ruleId', $this->urlFilterRule->id);

        /* build interface title */
        $this->adminTitle = $this->title.$camyks->get_translation('formitem_separator');
        if ($this->urlFilterRule->id == 0)
            $this->adminTitle .= $this->get_translation('urlfilter_rulenew');
        else
            $this->adminTitle .= $this->get_translation('urlfilter_ruleid', $this->urlFilterRule->id);

        /* build buttons */
        $this->buttons = array(
            array(
                'link'  => $this->get_adminLink(array('openTab'=>'URLFilter')),
                'title' => $camyks->get_translation('back'),
               ),
            array(
                'link'  => $this->form->get_HTMLSubmitLink(),
                'title' => $camyks->get_translation('valid'),
            )
       );

        /* update layout */
        $this->set_selectedLayout('admin_edit_urlFilterRule.html.inc');
    }

    /*
     * Initialise module object in admin/save_urlFilterRule mode.
     * @return void
     */
    private function init_admin_saveURLFilterRule() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* save rule */
        $this->urlFilterRule->id = isset($_REQUEST['ruleId']) ? (int)$_REQUEST['ruleId'] : 0;
        $this->urlFilterRule->get_fromHeader();
        if ($this->urlFilterRule->save()) {
            $this->text = $this->get_translation('rule_saved');
            $this->set_selectedLayout('admin_message.html.inc', 'camyks');
            $this->set_redirect($this->get_adminLink(array('openTab'=>'URLFilter')));
        } else {
            $this->urlFilterRule->get_fromItems();
            $this->init_admin_editURLFilterForm();
        }
    }

    /*
     * Initialise module object in admin/delete_urlFilterRule mode.
     * @return void
     */
    private function init_admin_deleteURLFilterRule() {
        global $camyks;

        /* check rights */
        if ($this->check_right(2) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* delete rule */
        $this->urlFilterRule->id = isset($_REQUEST['ruleId']) ? (int)$_REQUEST['ruleId'] : 0;
        if ($this->urlFilterRule->delete()) {
            $this->text = $this->get_translation('rule_deleted');
        } else {
            $this->text = $this->get_translation('rule_notdeleted');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink(array('openTab'=>'URLFilter')));
    }

    /*
     * Initialise module object in admin/edit_uafilterconfig mode
     * @return void
     */
    private function init_admin_editUAFilterConfig() {
        global $camyks;

        /* check rights */
        if ($this->check_right(1) === false)
            return $this->init_admin_actionNotAllowed();

        /* load configuration */
        $this->uaFilterConfig->get();

        /* get form */
        $this->form = new HTMLForm('edit_backupconfig', $this->get_adminLink(array('mode'=>'save_uafilterconfig')), 'POST');
        $this->form->set_object($this->uaFilterConfig);

        /* get buttons */
        $this->buttons = array(
            array(
                'link'  => $this->get_adminLink(),
                'title' => $camyks->get_translation('back'),
            ),
            array(
                'link'  => $this->form->get_HTMLSubmitLink(),
                'title' => $camyks->get_translation('valid'),
            )
        );

        /* update layout */
        $this->set_selectedLayout('admin_edit_uaFilterConfig.html.inc');
    }

    /**
     * Initialise module object in admin/save_uafilterconfig mode.
     * @return void
     */
    private function init_admin_saveUAFilterConfig() {
        global $camyks;

        /* check rights */
        if ($this->check_right(1) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* save config file */
        $this->uaFilterConfig->get_fromHeader();
        if ($this->uaFilterConfig->save()) {
            $this->text = $this->get_translation('config_saved');
        } else {
            $this->text = $this->get_translation('config_notsaved');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink());
    }

    /*
     * Initialise module object in admin/edit_backupconfig mode
     * @return void
     */
    private function init_admin_editBackUpConfig() {
        global $camyks;

        /* check rights */
        if ($this->check_right(3) === false)
            return $this->init_admin_actionNotAllowed();

        /* get values lists for backup tool */
        $this->get_backUpValues();

        /* get form */
        $this->form = new HTMLForm(
            'edit_backupconfig',
            $this->get_adminLink(array('mode'=>'save_backupconfig')),
            'POST');

        /* get buttons */
        $this->buttons = array(
            array(
                'link'  => $this->get_adminLink(array('openTab'=>'Backup')),
                'title' => $camyks->get_translation('back'),
            ),
            array(
                'link'  => $this->form->get_HTMLSubmitLink(),
                'title' => $camyks->get_translation('valid'),
            )
        );

        /* update layout */
        $this->set_selectedLayout('admin_editbackupconfig.html.inc');
    }

    /**
     * Initialise module object in admin/save_backupconfig mode.
     * @return void
     */
    private function init_admin_saveBackUpConfig() {
        global $camyks;

        /* check rights */
        if ($this->check_right(3) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* get values lists for backup tool */
        $this->get_backUpValues();

        /* get method value */
        $this->config->vars['backup_method'] = (isset($_REQUEST['backup_method']) and isset($this->backup_methods[$_REQUEST['backup_method']])) ? $_REQUEST['backup_method']:'manual';

        /* get compression value */
        $this->config->vars['backup_compression'] = (isset($_REQUEST['backup_compression']) and isset($this->backup_compressions[$_REQUEST['backup_compression']])) ? $_REQUEST['backup_compression']:'tar';

        /* get type value */
        $this->config->vars['backup_type'] = (isset($_REQUEST['backup_type']) and isset($this->backup_types[$_REQUEST['backup_type']]))? $_REQUEST['backup_type']:'complete';

        /* get temp folder value */
        $this->config->vars['backup_temp'] = (isset($_REQUEST['backup_temp']) ? $_REQUEST['backup_temp'] : '');

        /* get nextdate value */
        switch ($this->config->vars['backup_method']) {
            case 'daily':
                $this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m'), date('d')+1, date('Y'));
                break;
            case 'weekly':
                if (date('w') == 0) {
                    $d = 6;
                } else {
                    $d = date('w')-1;
                }
                $this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m'), date('d')-$d+7, date('Y'));
                break;
            case 'monthly':
                $this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m')+1, 1, date('Y'));
                break;
            default:
                $this->config->vars['backup_nextdate'] = 0;
                break;
        }

        /* save config file */
        if ($this->config->save()) {
            $this->text = $this->get_translation('config_saved');
        } else {
            $this->text = $this->get_translation('config_notsaved');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink(array('openTab'=>'Backup')));
    }

    /**
     * Initialise module object in admin/save_backupconfig mode.
     * @return void
     */
    private function init_admin_deleteBackUpFile() {
        global $camyks;

        /* check rights */
        if ($this->check_right(3) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        /* get backup */
        $this->backupfile->id = isset($_REQUEST['backup_id'])?(int)$_REQUEST['backup_id']:0;
        if ($bid > 0 and $this->backupfile->get()) {
            $this->backupfile->get_fromItems();

            /* try to delete file */
            if (file_exists($this->plugin_var_path.'/'.$this->backupfile->backupdir.'/'.$this->backupfile->vars['name']))
                unlink($this->plugin_var_path.'/'.$this->backupfile->backupdir.'/'.$this->backupfile->vars['name']);

            /* delete database informations */
            $this->backupfile->delete();
            $this->text = $this->get_translation('backup_deleted');
        } else {
            $this->text = $this->get_translation('backup_notdeleted');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink(array('openTab'=>'Backup')));
    }

    /**
     * Initialise module object in admin/edit_newbackupfile mode
     * @return void
     */
    private function init_admin_editNewBackUpFile() {
        global $camyks;

        /* check rights */
        if ($this->check_right(3) === false)
            return $this->init_admin_actionNotAllowed();

        /* get values lists for backup tool */
        $this->get_backUpValues();

        /* get form */
        $this->form = new HTMLForm(
                'edit_newbackupfile',
                $this->get_adminLink(array('mode'=>'save_newbackupfile')),
                'POST');

        /* get buttons */
        $this->buttons = array(
            array(
                'link'  => $this->get_adminLink(array('openTab'=>'Backup')),
                'title' => $camyks->get_translation('back'),
            ),
            array(
                'link'  => $this->form->get_HTMLSubmitLink(),
                'title' => $this->get_translation('backup_createbackup'),
            ),
       );

        /* update layout */
        $this->set_selectedLayout('admin_editnewbackupfile.html.inc');
    }

    /**
     * Initialise module object in admin/save_newbackupfile mode.
     * @return void
     */
    private function init_admin_saveNewBackUpFile() {
        global $camyks;

        /* check rights */
        if ($this->check_right(3) === false)
            return $this->init_admin_actionNotAllowed();

        /* disable admin menu */
        $this->disable_adminEngineMenus();

        $compression = isset($_REQUEST['backup_compression'])?$_REQUEST['backup_compression']:null;
        $type = isset($_REQUEST['backup_type'])?$_REQUEST['backup_type']:null;

        if ($this->backupfile->backup('manual', $type, $compression)) {
            $this->text = $this->get_translation('backup_saved');
        } else {
            $this->text = $this->get_translation('backup_failed');
        }
        $this->set_selectedLayout('admin_message.html.inc', 'camyks');
        $this->set_redirect($this->get_adminLink(array('openTab'=>'Backup')));
    }

    /**
     * Initialise object module in admin/checkCaMykSIntegrity mode.
     * @return void
     */
    private function init_admin_checkCaMykSIntegrity() {
        global $camyks;

        /* Load integrity file */
        if (!$this->load_library('Admin_SecurityToolsCaMykSIntegrityDescription')) {
            /* update layout */
            $this->disable_adminEngineMenus();
            $this->text = $this->get_translation('camyksintegritydescription_notfound');
            $this->set_selectedLayout('admin_message.html.inc', 'camyks');
            $this->set_redirect($this->get_adminLink(array('openTab'=>'Plugins')));
        }

        /* Define some constants */
        $camyks_normalised_header = "<?php\n/**\n * @brief";
        $camyks_version_pattern = " \* @version ([0-9\.]{3,})";
        $camyks_excluded_folders = array('.git', 'external');
        $camyks_excluded_files = array('.DS_Store', '.gitignore', 'dynamic.php.inc', 'dynamic.local.php.inc', 'Admin_SecurityToolsCaMykSIntegrityDescription.php.inc');

        /* Initialise result */
        $this->integrityCheckResult = array_merge($this->integrityCheckResult, array(
            'descriptionFileCount'  => count($this->integrityCheckResult['files']),

            'localFileCount'        => 0,

            'errorsOnExtraFiles'    => 0,
            'errorsOnMissingFiles'  => 0,
            'errorsOnChecksum'      => 0,
            'errorsOnMime'          => 0,
            'errorsOnHeader'        => 0,
            'errorsOnVersion'       => 0,
        ));

        /* Load local files */
        $files = folder_listFiles($camyks->get_confValue('engine_path'), true, $camyks_excluded_folders, $camyks_excluded_files);

        /* Define local files count in result */
        $this->integrityCheckResult['localFileCount'] = count($files);

        /* Load files information */
        foreach ($files as  $file) {
	    $filePath = $camyks->get_confValue('engine_path').'/'.$file;
            /* Build file check */
            $result = array(
                'status'            => 'checked',
                'errors'            => array(),
                'checksumLocal'     => hash_file('sha256', $filePath),
                'mimeLocal'         => mime_content_type($filePath),
                'normalisedLocal'   => 0,
                'versionLocal'      => '',
            );

            /* Load file beginning */
            $beginning = file_get_contents($filePath, null, null, null, 500);

            /* Check for normalised file */
            if (substr($beginning, 0, strlen($camyks_normalised_header)) == $camyks_normalised_header)
                $result['normalisedLocal'] = 1;

            /* Check for file version */
            if (preg_match('#'.$camyks_version_pattern.'#', $beginning, $matches))
                $result['versionLocal'] = $matches[1];

            /* Check if file exists */
            if (!isset($this->integrityCheckResult['files'][$file])) {
                $result['status'] = 'error';
                $result['errors'][] = 'extra';
                $this->integrityCheckResult['files'][$file] = $result;
                $this->integrityCheckResult['errorsOnExtraFiles'] ++;
            } else {
                $this->integrityCheckResult['files'][$file] = array_merge($result, $this->integrityCheckResult['files'][$file]);
                $check = $this->integrityCheckResult['files'][$file];

                if ($check['checksumLocal'] != $check['checksum']) {
                    $this->integrityCheckResult['files'][$file]['status'] = 'error';
                    $this->integrityCheckResult['files'][$file]['errors'][] = 'checksum';
                    $this->integrityCheckResult['errorsOnChecksum'] ++;
                }

                if ($check['mimeLocal'] != $check['mime']) {
                    $this->integrityCheckResult['files'][$file]['status'] = 'error';
                    $this->integrityCheckResult['files'][$file]['errors'][] = 'mime';
                    $this->integrityCheckResult['errorsOnMime'] ++;
                }

                if ($check['normalisedLocal'] != $check['normalised']) {
                    $this->integrityCheckResult['files'][$file]['status'] = 'error';
                    $this->integrityCheckResult['files'][$file]['errors'][] = 'header';
                    $this->integrityCheckResult['errorsOnHeader'] ++;
                }

                if ($check['versionLocal'] != $check['version']) {
                    $this->integrityCheckResult['files'][$file]['status'] = 'error';
                    $this->integrityCheckResult['files'][$file]['errors'][] = 'version';
                    $this->integrityCheckResult['errorsOnVersion'] ++;
                }
            }
        }

        /* Search for missing files */
        foreach ($this->integrityCheckResult['files'] as &$file) {
            if (!isset($file['status'])) {
                $file['status'] = 'error';
                $file['errors'] = array('missing');
                $this->integrityCheckResult['errorsOnMissingFiles'] ++;
            }
        }

        /* button list for buttons bar */
        $this->buttons = array(
            array(
                'title' => $camyks->get_translation('back'),
                'link'  => $this->get_adminLink(),
            ),
        );

        /* update layout */
        $this->set_selectedLayout('admin_check_CaMykSIntegrity.html.inc');
    }

    /* Mark: Request mode sub methods */

    /**
     * Execute module object in request mode / add article.
     * @return void
     */
    private function execute_request_checkIPAddress() {
        global $camyks;

        /* check header parameters */
        if (!isset($_REQUEST['ip']))
            return false;
        if (!isset($_REQUEST['section']))
            return false;

        /* get parameters */
        $ip = trim($_REQUEST['ip']);
        $section = (int)$_REQUEST['section'];

        /* load result */
        $result = $this->ipfilterrule->check_IPAddress($ip, $section);

        /* send default error result */
        $this->answer->send_asJSON(array('status'=>'success', 'action'=>'checkIPAddress', 'result'=>$result));
    }

    /* Mark: Specific tool methods */

    /**
     * Check all security tools.
     * @return void
     */
    private function check_security() {
        global $camyks;

        /* Check plugin is installed */
        if (!$this->is_installed())
            return;

        /* IP Filter */
        if ($this->config->vars['ipfilter'])
            $this->ipfilterrule->check_security();

        /* URL Filter */
        if ($this->config->vars['urlfilter'])
            $this->urlFilterRule->check_security();

        /* UA Filter */
        if ($this->config->vars['uafilter']) {
            $this->uaFilterConfig->get();
            $this->uaFilterConfig->check_security();
        }

        /* BackUp */
        if ($this->config->vars['backup']) {
            if ($camyks->mode == CAMYKS_MODE_ADMIN
             and $this->config->vars['backup_method'] != 'manual'
             and mktime() > $this->config->vars['backup_nextdate']) {
                /* call backup method at the end of the whole script */
                register_shutdown_function('_Admin_Securitytools_execute_backup');
            }
        }
    }

    /* Mark: IP Filter rule related methods */

    /**
     * Return IP Filter rule status list
     * @return array
     */
    public function get_ipFilterRuleStatusList() {
        return $this->ipfilterrule->get_statusList();
    }

    /**
     * Return IP Filter rules status list
     * @param array $params
     * @return array
     */
    public function get_ipFilterRulesStatusList($params=array()) {
        return $this->ipfilterrule->get_multiStatusList($params);
    }

    /**
     * Return IP Filter rule permission list
     * @return array
     */
    public function get_ipFilterRulePermissionList() {
        return $this->ipfilterrule->get_permissionList();
    }

    /**
     * Return IP Filter rules permission list
     * @param array $params
     * @return array
     */
    public function get_ipFilterRulesPermissionList($params=array()) {
        return $this->ipfilterrule->get_multiPermissionList($params);
    }

    /**
     * Return IP Filter rule permission icon list
     * @return array
     */
    public function get_ipFilterRulePermissionIconList() {
        return $this->ipfilterrule->get_permissionIconList();
    }

    /**
     * Return IP Filter rule site mode list
     * @return array
     */
    public function get_ipFilterRulePSideModeList() {
        return $this->ipfilterrule->get_siteModeList();
    }

    /**
     * Check if IP Filter tool is enabled in configuration.
     * @return boolean
     */
    public function is_ipFilterEnabled() {
        return (bool)$this->config->vars['ipfilter'];
    }

    /**
     * Check given IP address against active IP Filter rules.
     * @param string $ip
     * @param integer $section
     * @return array
     */
    public function check_ipAddress($ip, $section=0) {
        return $this->ipfilterrule->check_IPAddress($ip, $section);
    }

    /**
     * Load IP Filter rules
     * @return void
     */
    private function get_IPFilterRules() {
        $this->ipfilterrules = $this->ipfilterrule->get_objectList();
    }

    /* Mark: URL Filter rule related methods */

    /**
     * Return URL Filter rule status list
     * @return array
     */
    public function get_urlFilterRuleStatusList() {
        return $this->urlFilterRule->get_statusList();
    }

    /**
     * Return URL Filter rules status list
     * @param array $params
     * @return array
     */
    public function get_urlFilterRulesStatusList($params=array()) {
        return $this->urlFilterRule->get_multiStatusList($params);
    }

    /* Mark: Backup related methods */

    /**
     * Load back up files.
     * @return void
     */
    private function get_backUpFiles() {
        $this->backupfiles = $this->backupfile->get_objectList();
    }

    /**
     * Load all needed backup values.
     * @return void
     */
    private function get_backUpValues() {
        $this->backup_methods = $this->get_backupMethodsList();
        $this->backup_compressions = $this->get_backupCompressionsList();
        $this->backup_types = $this->get_backupTypesList();
    }

    /**
     * Return backup methods list.
     * @return array
     */
    private function get_backupMethodsList() {
        $list = array();
        $list['manual'] = $this->get_translation('backup_method_manual');
        $list['daily'] = $this->get_translation('backup_method_daily');
        $list['weekly'] = $this->get_translation('backup_method_weekly');
        $list['monthly'] = $this->get_translation('backup_method_monthly');
        return $list;
    }

    /**
     * Return backup compressions list
     * @return array
     */
    private function get_backupCompressionsList() {
        $list = array();
        $list['tar'] = $this->get_translation('backup_compression_tar');
        $list['tgz'] = $this->get_translation('backup_compression_tgz');
        $list['tbz'] = $this->get_translation('backup_compression_tbz');
        $list['zip'] = $this->get_translation('backup_compression_zip');
        return $list;
    }

    /**
     * Return backup types list.
     * @return array
     */
    private function get_backupTypesList() {
        $list = array();
        $list['complete'] = $this->get_translation('backup_type_complete');
        $list['data'] = $this->get_translation('backup_type_data');
        $list['file'] = $this->get_translation('backup_type_file');
        return $list;
    }

    /* Mark: Updates methods */

    /**
     * Apply version 1.1 update.
     * @return boolean success
     */
    private function update_toVersion1_1() {
        return ($this->urlFilterRule->install());
    }
}

/* static methods */

/**
 * Execute backup.
 * @return void
 * @private
 */
function _Admin_Securitytools_execute_backup() {
    global $camyks;

    /* get Admin_SecurityTool module */
    $_this = $camyks->modules['Admin_SecurityTools'];

    /* update next backup date */
    switch ($_this->config->vars['backup_method']) {
        case 'daily':
            $_this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m'), date('d')+1, date('Y'));
            break;
        case 'weekly':
            if (date('w') == 0) {
                $d = 6;
            } else {
                $d = date('w')-1;
            }
            $_this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m'), date('d')-$d+7, date('Y'));
            break;
        case 'monthly':
            $_this->config->vars['backup_nextdate'] = mktime(0, 0, 0, date('m')+1, 1, date('Y'));
            break;
        default:
            $_this->config->vars['backup_nextdate'] = 0;
            break;
    }
    $_this->config->save();

    /* backup */
    return $_this->backupfile->backup();
}
?>
