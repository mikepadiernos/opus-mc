# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
add_definitions(-DTRANSLATION_DOMAIN=\"kmail\")

qt_generate_dbus_interface(kmkernel.h org.kde.kmail.kmail.xml OPTIONS -a)
qt_generate_dbus_interface(editor/kmcomposerwin.h org.kde.kmail.mailcomposer.xml OPTIONS -a)

add_custom_target(
    kmail_xml
    ALL
    DEPENDS
        ${kmail_BINARY_DIR}/src/org.kde.kmail.kmail.xml
    DEPENDS
        ${kmail_BINARY_DIR}/src/org.kde.kmail.mailcomposer.xml
    COMMENT "Generate the inherited mail interfaces used within the private runtime."
)

add_subdirectory(pics)
add_subdirectory(icons)

########### kmailprivate ###############

set(kmail_debugcategory_SRCS)
ecm_qt_declare_logging_category(kmail_debugcategory_SRCS HEADER kmail_debug.h IDENTIFIER KMAIL_LOG CATEGORY_NAME org.kde.pim.kmail
    DESCRIPTION "kmail (kmail)"
    OLD_CATEGORY_NAMES log_kmail
    EXPORT KMAIL
)

ecm_qt_declare_logging_category(kmail_debugcategory_SRCS HEADER kmail_undo_send_debug.h IDENTIFIER KMAIL_UNDO_SEND_LOG CATEGORY_NAME org.kde.pim.kmail.undo.send
    DESCRIPTION "kmail undo send (kmail)"
    OLD_CATEGORY_NAMES log_undo_send_kmail
    EXPORT KMAIL
)

ecm_qt_declare_logging_category(kmail_debugcategory_SRCS HEADER kmail_activities_debug.h IDENTIFIER KMAIL_ACTIVITIES_LOG CATEGORY_NAME org.kde.pim.kmail.activities
    DESCRIPTION "kmail activities (kmail)"
    EXPORT KMAIL
)

add_library(kmailprivate)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        kmailprivate
        PRIVATE
            <QObject>
            <QString>
            <QStringList>
            <QList>
            <QUrl>
            <QPointer>
            <QTimer>
            <QWidget>
            <QAction>
            <QIcon>
            <QMenu>
            <QLabel>
            <QVBoxLayout>
            <QHBoxLayout>
            <KLocalizedString>
            <KConfigGroup>
            <KSharedConfig>
            <memory>
    )
endif()
if(KMAIL_WITH_KUSERFEEDBACK)
    target_sources(
        kmailprivate
        PRIVATE
            userfeedback/accountinfosource.cpp
            userfeedback/accountinfosource.h
            userfeedback/plugininfosource.cpp
            userfeedback/plugininfosource.h
            userfeedback/kmailuserfeedbackprovider.cpp
            userfeedback/kmailuserfeedbackprovider.h
    )
endif()

target_sources(
    kmailprivate
    PRIVATE
        ${kmail_debugcategory_SRCS}
        attributes/taskattribute.cpp
        folderarchive/folderarchiveaccountinfo.cpp
        folderarchive/folderarchiveutil.cpp
        folderarchive/folderarchivecache.cpp
        folderarchive/folderarchiveagentcheckcollection.cpp
        folderarchive/folderarchivemanager.cpp
        folderarchive/folderarchiveagentjob.cpp
        collectionpage/collectiontemplatespage.cpp
        collectionpage/collectionviewpage.cpp
        collectionpage/collectionquotapage.cpp
        collectionpage/collectionquotawidget.cpp
        collectionpage/collectionmailinglistpage.cpp
        collectionpage/collectionshortcutpage.cpp
        configuredialog/configagentdelegate.cpp
        configuredialog/configuredialoglistview.cpp
        configuredialog/configuredialog.cpp
        configuredialog/configuredialog_p.cpp
        configuredialog/configuremiscpage.cpp
        configuredialog/configuresecuritypage.cpp
        configuredialog/configurecomposerpage.cpp
        configuredialog/configureappearancepage.cpp
        configuredialog/configureaccountpage.cpp
        configuredialog/configurepluginpage.cpp
        configuredialog/configureaccessibilitypage.cpp
        configuredialog/configureaccessibilitypage.h
        configuredialog/colorlistbox.cpp
        configuredialog/settingspagelist.cpp
        configuredialog/featuresettingswidget.cpp
        configuredialog/areavisibilitysettingswidget.cpp
        configuredialog/windowtoolbarssettingswidget.cpp
        configuredialog/searchfilterssettingswidget.cpp
        configuredialog/sidebarsettingswidget.cpp
        configuredialog/iconnormalizationsettingswidget.cpp
        configuredialog/iconnormalizationsettings.cpp
        configuredialog/configureplugins/configurepluginslistwidget.cpp
        searchdialog/kmsearchmessagemodel.cpp
        searchdialog/quicksearchtofullsearch.cpp
        searchdialog/searchpatternwarning.cpp
        searchdialog/searchfolderkind.cpp
        searchdialog/kmailsearchpatternedit.cpp
        searchdialog/searchwindowdialog.cpp
        searchdialog/searchdescriptionattribute.cpp
        searchdialog/searchfolderresult.cpp
        searchdialog/incompleteindexdialog.cpp
        identity/identitydialog.cpp
        identity/signatureconfigurator.cpp
        identity/signatureconfigurator.h
        identity/signaturerichtexteditor.cpp
        identity/signaturerichtexteditor_p.h
        identity/xfaceconfigurator.cpp
        identity/encodedimagepicker.cpp
        identity/newidentitydialog.cpp
        identity/identityeditvcarddialog.cpp
        identity/identityaddvcarddialog.cpp
        identity/identityinvalidfolder.cpp
        identity/identityfolderrequester.cpp
        identity/identitytreengwidget.h
        identity/identitytreengwidget.cpp
        identity/identityngpage.cpp
        identity/identityngpage.h
        identity/identityexpirespamfolderdialog.h
        identity/identityexpirespamfolderdialog.cpp
        editor/kmcomposereditorng.cpp
        editor/encryptionstate.cpp
        editor/subjectlineeditwithautocorrection.cpp
        editor/subjectlineeditwithautocorrection.h
        editor/composer.cpp
        editor/kmcomposerwin.cpp
        editor/attachment/attachmentcontroller.cpp
        editor/attachment/attachmentview.cpp
        editor/widgets/cryptostateindicatorwidget.cpp
        editor/validatesendmailshortcut.cpp
        editor/kmcomposerglobalaction.cpp
        editor/kmcomposerupdatetemplatejob.cpp
        editor/kmcomposercreatenewcomposerjob.cpp
        editor/pimmessagebox.cpp
        editor/warningwidgets/externaleditorwarning.cpp
        editor/warningwidgets/attachmentmissingwarning.cpp
        editor/warningwidgets/incorrectidentityfolderwarning.cpp
        editor/warningwidgets/attachmentaddedfromexternalwarning.cpp
        editor/warningwidgets/toomanyrecipientswarning.cpp
        editor/warningwidgets/nearexpirywarning.cpp
        editor/potentialphishingemail/potentialphishingemailwarning.cpp
        editor/potentialphishingemail/potentialphishingemailjob.cpp
        editor/potentialphishingemail/potentialphishingdetaildialog.cpp
        editor/potentialphishingemail/potentialphishingdetailwidget.cpp
        dialog/archivefolderdialog.cpp
        dialog/archivefoldernotice.cpp
        dialog/addemailtoexistingcontactdialog.cpp
        dialog/kmknotify.cpp
        dialog/spellcheckerconfigdialog.cpp
        job/addressvalidationjob.cpp
        job/createnewcontactjob.cpp
        job/addemailtoexistingcontactjob.cpp
        job/createtaskjob.cpp
        job/savedraftjob.cpp
        job/removeduplicatemailjob.cpp
        job/createfollowupreminderonexistingmessagejob.cpp
        job/removecollectionjob.cpp
        job/saveasfilejob.cpp
        job/markallmessagesasreadinfolderandsubfolderjob.cpp
        job/removeduplicatemessageinfolderandsubfolderjob.cpp
        job/handleclickedurljob.cpp
        job/composenewmessagejob.cpp
        job/opencomposerjob.cpp
        job/newmessagejob.cpp
        job/opencomposerhiddenjob.cpp
        job/fillcomposerjob.cpp
        job/createreplymessagejob.cpp
        job/createforwardmessagejob.cpp
        job/dndfromarkjob.cpp
        job/clearcachejobinfolderandsubfolderjob.cpp
        job/clearcachejobinfolderandsubfolderjob.h
        widgets/collectionpane.cpp
        widgets/vacationscriptindicatorwidget.cpp
        widgets/displaymessageformatactionmenu.cpp
        widgets/messageformattabbar.cpp
        widgets/accentfoldericon.cpp
        widgets/folderaccordion.cpp
        widgets/folderroles.cpp
        widgets/expirefolderaction.cpp
        widgets/folderaccordionheader.cpp
        widgets/maintoolbaractions.cpp
        widgets/featureworkspacestack.cpp
        widgets/featureselector.cpp
        widgets/featureaccordion.cpp
        widgets/attachmentcolumn.cpp
        widgets/foldercolumns.cpp
        widgets/messagecontacts.cpp
        widgets/messagecontactsselector.cpp
        contacts/contactmenuactions.cpp
        features/featureregistry.cpp
        accounts/accountcolors.cpp
        accounts/accountnames.cpp
        accounts/changejournal.cpp
        accounts/googleaccountdialog.cpp
        accounts/googleaccountsetup.cpp
        accounts/googlemailsignin.cpp
        accounts/googlesignindialog.cpp
        accounts/nextcloudaccountdialog.cpp
        accounts/nextcloudsignin.cpp
        accounts/onlineaccounts.cpp
        accounts/conflictreport.cpp
        accounts/accountlistmodel.cpp
        accounts/accountsync.cpp
        accounts/accountsyncmonitor.cpp
        temporaryattachmentcleanup.cpp
        accounts/accountswindow.cpp
        accounts/localsources.cpp
        accounts/localfirstproxymodel.cpp
        operations/operationdetailsdialog.cpp
        operations/operationlog.cpp
        operations/operationswindow.cpp
        operations/operationtracker.cpp
        widgets/sidebarpresentation.cpp
        widgets/areashortcuts.cpp
        widgets/columnnavigator.cpp
        widgets/navigationlettersdialog.cpp
        widgets/pinnedviews.cpp
        widgets/messagelistspacing.cpp
        widgets/plasmaaccent.cpp
        widgets/senderavatar.cpp
        widgets/senderavatarstrip.cpp
        widgets/addressbookphotos.cpp
        widgets/messagelistview.cpp
        widgets/classicmessagelist.cpp
        widgets/opusmessagelistsettings.cpp
        widgets/opusmessagemodel.cpp
        widgets/opusmessagetree.cpp
        widgets/opusmessagelist.cpp
        widgets/messagelistfactory.cpp
        widgets/messagelistsearch.cpp
        widgets/messageliststate.cpp
        widgets/messagelisttoolbareditor.cpp
        widgets/messagelisttoolbarlayout.cpp
        widgets/filtertabbar.cpp
        widgets/filtertabmemory.cpp
        widgets/searchfieldaction.cpp
        widgets/searchfieldactions.cpp
        widgets/statusfilteractions.cpp
        widgets/messagelisttoolbar.cpp
        widgets/statusindicators.cpp
        widgets/statusmessagelabel.cpp
        widgets/pendingkeys.cpp
        widgets/messagelistselection.cpp
        widgets/foldericonsize.cpp
        widgets/folderheadermenu.cpp
        widgets/iconnormalizer.cpp
        widgets/iconnormalizationstyle.cpp
        widgets/linevisibilitystyle.cpp
        widgets/accentselectionstyle.cpp
        widgets/kactionmenutransport.cpp
        widgets/kactionmenuaccount.cpp
        widgets/zoomlabelwidget.cpp
        tag/tagactionmanager.cpp
        tag/tagselectdialog.cpp
        tag/tagmonitormanager.cpp
        plugininterface/kmailplugininterface.cpp
        plugininterface/kmailplugincheckbeforedeletingmanagerinterface.cpp
        editor/plugininterface/kmailplugineditormanagerinterface.cpp
        editor/plugininterface/kmailplugineditorcheckbeforesendmanagerinterface.cpp
        editor/plugininterface/kmailplugineditorinitmanagerinterface.cpp
        editor/plugininterface/kmailplugineditorconverttextmanagerinterface.cpp
        editor/plugininterface/kmailplugingrammareditormanagerinterface.cpp
        sieveimapinterface/kmailsieveimapinstanceinterface.cpp
        sieveimapinterface/kmsieveimappasswordprovider.cpp
        undosend/undosendcombobox.cpp
        undosend/undosendmanager.cpp
        undosend/undosendcreatejob.cpp
        kmmainwin.cpp
        settings/kmailsettings.cpp
        kmreaderwin.cpp
        kmsystemtray.cpp
        unityservicemanager.cpp
        kmundoredomanager.h
        kmundoredomanager.cpp
        kmkernel.cpp
        commandlineinfo.h
        commandlineinfo.cpp
        kmcommands.cpp
        kmreadermainwin.cpp
        kmmainwidget.cpp
        aboutdata.cpp
        mailserviceimpl.cpp
        mailservicemessage.cpp
        secondarywindow.cpp
        util.cpp
        kmail_options.h
        messageactions.cpp
        foldershortcutactionmanager.cpp
        kmlaunchexternalcomponent.cpp
        manageshowcollectionproperties.cpp
        kmail.qrc
        attributes/taskattribute.h
        folderarchive/folderarchiveaccountinfo.h
        folderarchive/folderarchiveutil.h
        folderarchive/folderarchivecache.h
        folderarchive/folderarchiveagentcheckcollection.h
        folderarchive/folderarchivemanager.h
        folderarchive/folderarchiveagentjob.h
        collectionpage/collectiontemplatespage.h
        collectionpage/collectionviewpage.h
        collectionpage/collectionquotapage.h
        collectionpage/collectionquotawidget.h
        collectionpage/collectionmailinglistpage.h
        collectionpage/collectionshortcutpage.h
        configuredialog/configagentdelegate.h
        configuredialog/configuredialoglistview.h
        configuredialog/configuredialog.h
        configuredialog/configuredialog_p.h
        configuredialog/configuremiscpage.h
        configuredialog/configuresecuritypage.h
        configuredialog/configurecomposerpage.h
        configuredialog/configureappearancepage.h
        configuredialog/configureaccountpage.h
        configuredialog/configurepluginpage.h
        configuredialog/colorlistbox.h
        configuredialog/settingspagelist.h
        configuredialog/featuresettingswidget.h
        configuredialog/sidebarsettingswidget.h
        configuredialog/configureplugins/configurepluginslistwidget.h
        searchdialog/kmsearchmessagemodel.h
        searchdialog/quicksearchtofullsearch.h
        searchdialog/searchpatternwarning.h
        searchdialog/searchfolderkind.h
        searchdialog/kmailsearchpatternedit.h
        searchdialog/searchwindowdialog.h
        searchdialog/searchdescriptionattribute.h
        searchdialog/searchfolderresult.h
        searchdialog/incompleteindexdialog.h
        identity/identitydialog.h
        identity/xfaceconfigurator.h
        identity/encodedimagepicker.h
        identity/newidentitydialog.h
        identity/identityeditvcarddialog.h
        identity/identityaddvcarddialog.h
        identity/identityinvalidfolder.h
        identity/identityfolderrequester.h
        editor/kmcomposereditorng.h
        editor/composer.h
        editor/composersendhow.h
        editor/encryptionstate.h
        editor/kmcomposerwin.h
        editor/attachment/attachmentcontroller.h
        editor/attachment/attachmentview.h
        editor/widgets/cryptostateindicatorwidget.h
        editor/validatesendmailshortcut.h
        editor/kmcomposerglobalaction.h
        editor/kmcomposerupdatetemplatejob.h
        editor/kmcomposercreatenewcomposerjob.h
        editor/pimmessagebox.h
        editor/warningwidgets/externaleditorwarning.h
        editor/warningwidgets/attachmentmissingwarning.h
        editor/warningwidgets/incorrectidentityfolderwarning.h
        editor/warningwidgets/attachmentaddedfromexternalwarning.h
        editor/warningwidgets/toomanyrecipientswarning.h
        editor/warningwidgets/nearexpirywarning.h
        editor/potentialphishingemail/potentialphishingemailwarning.h
        editor/potentialphishingemail/potentialphishingemailjob.h
        editor/potentialphishingemail/potentialphishingdetaildialog.h
        editor/potentialphishingemail/potentialphishingdetailwidget.h
        dialog/archivefolderdialog.h
        dialog/archivefoldernotice.h
        dialog/addemailtoexistingcontactdialog.h
        dialog/kmknotify.h
        dialog/spellcheckerconfigdialog.h
        job/addressvalidationjob.h
        job/createnewcontactjob.h
        job/addemailtoexistingcontactjob.h
        job/createtaskjob.h
        job/savedraftjob.h
        job/removeduplicatemailjob.h
        job/createfollowupreminderonexistingmessagejob.h
        job/removecollectionjob.h
        job/saveasfilejob.h
        job/markallmessagesasreadinfolderandsubfolderjob.h
        job/removeduplicatemessageinfolderandsubfolderjob.h
        job/handleclickedurljob.h
        job/composenewmessagejob.h
        job/opencomposerjob.h
        job/newmessagejob.h
        job/opencomposerhiddenjob.h
        job/fillcomposerjob.h
        job/createreplymessagejob.h
        job/createforwardmessagejob.h
        job/dndfromarkjob.h
        widgets/collectionpane.h
        widgets/vacationscriptindicatorwidget.h
        widgets/displaymessageformatactionmenu.h
        widgets/messageformattabbar.h
        widgets/accentfoldericon.h
        widgets/folderaccordion.h
        widgets/folderroles.h
        widgets/expirefolderaction.h
        widgets/folderaccordionheader_p.h
        widgets/folderaccordionmodel_p.h
        widgets/maintoolbaractions.h
        widgets/columnnavigator.h
        widgets/navigationlettersdialog.h
        widgets/pinnedviews.h
        widgets/messagelistspacing.h
        widgets/accentselectionstyle.h
        widgets/plasmaaccent.h
        widgets/senderavatar.h
        widgets/senderavatarstrip.h
        widgets/addressbookphotos.h
        widgets/messagelistview.h
        widgets/classicmessagelist.h
        widgets/opusmessagelistsettings.h
        widgets/opusmessagemodel.h
        widgets/opusmessagetree.h
        widgets/opusmessagelist.h
        widgets/messagelistfactory.h
        widgets/messagelistsearch.h
        widgets/messageliststate.h
        widgets/messagelisttoolbareditor.h
        widgets/messagelisttoolbarlayout.h
        widgets/filtertabbar.h
        widgets/filtertabmemory.h
        widgets/searchfieldaction.h
        widgets/searchfieldactions.h
        widgets/statusfilteractions.h
        widgets/messagelisttoolbar.h
        widgets/statusindicators.h
        widgets/statusmessagelabel.h
        widgets/pendingkeys.h
        widgets/featureworkspacestack.h
        features/featureregistry.h
        accounts/accountcolors.h
        accounts/accountnames.h
        accounts/changejournal.h
        accounts/googleaccountdialog.h
        accounts/googleaccountsetup.h
        accounts/googlemailsignin.h
        accounts/googlesignindialog.h
        accounts/nextcloudaccountdialog.h
        accounts/nextcloudsignin.h
        accounts/onlineaccounts.h
        accounts/conflictreport.h
        accounts/accountlistmodel.h
        accounts/accountsync.h
        accounts/accountsyncmonitor.h
        temporaryattachmentcleanup.h
        accounts/accountswindow.h
        accounts/localsources.h
        operations/operationdetailsdialog.h
        operations/operationlog.h
        operations/operationswindow.h
        operations/operationtracker.h
        widgets/sidebarpresentation.h
        widgets/foldericonsize.h
        widgets/folderheadermenu.h
        widgets/kactionmenutransport.h
        widgets/kactionmenuaccount.h
        widgets/zoomlabelwidget.h
        tag/tagactionmanager.h
        tag/tagselectdialog.h
        tag/tagmonitormanager.h
        plugininterface/kmailplugininterface.h
        plugininterface/kmailplugincheckbeforedeletingmanagerinterface.h
        editor/plugininterface/kmailplugineditormanagerinterface.h
        editor/plugininterface/kmailplugineditorcheckbeforesendmanagerinterface.h
        editor/plugininterface/kmailplugineditorinitmanagerinterface.h
        editor/plugininterface/kmailplugineditorconverttextmanagerinterface.h
        editor/plugininterface/kmailplugingrammareditormanagerinterface.h
        sieveimapinterface/kmailsieveimapinstanceinterface.h
        sieveimapinterface/kmsieveimappasswordprovider.h
        undosend/undosendcombobox.h
        undosend/undosendmanager.h
        undosend/undosendcreatejob.h
        kmmainwin.h
        settings/kmailsettings.h
        kmreaderwin.h
        kmsystemtray.h
        unityservicemanager.h
        kmkernel.h
        kmcommands.h
        kmreadermainwin.h
        kmmainwidget.h
        aboutdata.h
        mailserviceimpl.h
        mailservicemessage.h
        secondarywindow.h
        util.h
        messageactions.h
        foldershortcutactionmanager.h
        kmlaunchexternalcomponent.h
        manageshowcollectionproperties.h
        historyswitchfolder/collectionswitchertreeview.cpp
        historyswitchfolder/collectionswitchertreeview.h
        historyswitchfolder/collectionswitchertreeviewmanager.h
        historyswitchfolder/collectionswitchertreeviewmanager.cpp
        historyswitchfolder/collectionswitchermodel.h
        historyswitchfolder/collectionswitchermodel.cpp
        historyclosedreader/historyclosedreaderinfo.h
        historyclosedreader/historyclosedreaderinfo.cpp
        historyclosedreader/historyclosedreadermanager.h
        historyclosedreader/historyclosedreadermanager.cpp
        historyclosedreader/historyclosedreadermenu.h
        historyclosedreader/historyclosedreadermenu.cpp
        snooze/snoozefilterproxymodel.h
        snooze/snoozefilterproxymodel.cpp
        snooze/snoozemenu.h
        snooze/snoozemenu.cpp
        snooze/snoozemessagesjob.h
        snooze/snoozemessagesjob.cpp
        snooze/snoozeselectdatetimedialog.h
        snooze/snoozeselectdatetimedialog.cpp
        snooze/snoozeutil.h
        snooze/snoozeutil.cpp
)

if(KMAIL_HAVE_ACTIVITY_SUPPORT)
    target_sources(
        kmailprivate
        PRIVATE
            activities/activitiesmanager.h
            activities/activitiesmanager.cpp
            activities/transportactivities.h
            activities/transportactivities.cpp
            activities/identityactivities.h
            activities/identityactivities.cpp
            activities/ldapactivities.cpp
            activities/ldapactivities.h
            activities/accountactivities.h
            activities/accountactivities.cpp
    )
    if(BUILD_TESTING)
        add_subdirectory(activities/autotests)
    endif()
endif()

if(KPim6AkonadiSearch_FOUND)
    target_sources(
        kmailprivate
        PRIVATE
            search/checkindexingmanager.cpp
            search/checkindexingjob.cpp
            search/checkindexingmanager.h
            search/checkindexingjob.h
    )
endif()

qt_add_dbus_adaptor(kmailprivate_LIB_SRCS
    ${kmail_BINARY_DIR}/src/org.kde.kmail.mailcomposer.xml editor/kmcomposerwin.h KMComposerWin
)

qt_add_dbus_adaptor(kmailprivate_LIB_SRCS
    ${kmail_BINARY_DIR}/src/org.kde.kmail.kmail.xml kmkernel.h KMKernel
)
qt_add_dbus_adaptor(kmailprivate_LIB_SRCS
    ${MAILTRANSPORT_DBUS_SERVICE} mailserviceimpl.h
    KMail::MailServiceImpl
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ${kmail_BINARY_DIR}/src/org.kde.kmail.kmail.xml
)
qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/archivemailagent/org.freedesktop.Akonadi.ArchiveMailAgent.xml
)
qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/sendlateragent/org.freedesktop.Akonadi.SendLaterAgent.xml
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/mailmergeagent/org.freedesktop.Akonadi.MailMergeAgent.xml
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    dbusinterface/org.freedesktop.Akonadi.NewMailNotifier.xml
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/followupreminderagent/org.freedesktop.Akonadi.FollowUpReminder.xml
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/mailfilteragent/org.freedesktop.Akonadi.MailFilterAgent.xml
)

qt_add_dbus_interfaces(kmailprivate_LIB_SRCS
    ../agents/snoozeagent/org.freedesktop.Akonadi.SnoozeAgent.xml
)

ki18n_wrap_ui(kmailprivate
    ui/smimeconfiguration.ui
    ui/miscpagemaintab.ui
    ui/securitypageencryptiontab.ui
    ui/securitypagegeneraltab.ui
    ui/securitypagemdntab.ui
    ui/accountspagereceivingtab.ui
    ui/searchwindow.ui
    ui/incompleteindexdialog.ui
    ui/xfaceconfigurator.ui
    ui/encodedimagepicker.ui
    ui/identityngpage.ui
)

kconfig_add_kcfg_files(kmailprivate_LIB_SRCS
    settings/globalsettings_kmail.kcfgc
    editor/custommimeheader/custommimeheader.kcfgc
)

set(kmail_userfeedback_LIB)
if(KMAIL_WITH_KUSERFEEDBACK)
    set(kmail_userfeedback_LIB KF6::UserFeedbackWidgets)
endif()

target_sources(kmailprivate PRIVATE ${kmailprivate_LIB_SRCS})
if(OPUS_MC_WITH_CONTACTS_WORKSPACE)
    target_sources(
        kmailprivate
        PRIVATE
            contacts/contactdestinations.cpp
            contacts/contactdestinations.h
            contacts/contactfavorites.cpp
            contacts/contactfavorites.h
            contacts/contactduplicates.cpp
            contacts/contactduplicates.h
            contacts/contacthandoffs.cpp
            contacts/contacthandoffs.h
            contacts/contactsworkspace.cpp
            contacts/contactsworkspace.h
            contacts/duplicatesdialog.cpp
            contacts/duplicatesdialog.h
            contacts/vcardtransfer.cpp
            contacts/vcardtransfer.h
    )
endif()
if(OPUS_MC_WITH_CALENDAR OR OPUS_MC_WITH_TASKS)
    target_sources(
        kmailprivate
        PRIVATE
            calendar/calendarsourcefiltermodel.cpp
            calendar/calendarsourcefiltermodel.h
            calendar/calendarsources.cpp
            calendar/calendarsources.h
            calendar/invitations.cpp
            calendar/invitations.h
            calendar/eventreminders.cpp
            calendar/eventreminders.h
            calendar/icstransfer.cpp
            calendar/icstransfer.h
            calendar/repeatrule.cpp
            calendar/repeatrule.h
            calendar/sourcelabelmodel.cpp
            calendar/sourcelabelmodel.h
    )
    target_link_libraries(kmailprivate PRIVATE KPim6::AkonadiCalendar)
endif()
if(OPUS_MC_WITH_CALENDAR)
    target_sources(
        kmailprivate
        PRIVATE
            calendar/agendamodel.cpp
            calendar/agendamodel.h
            calendar/calendarsubscription.cpp
            calendar/calendarsubscription.h
            calendar/calendarworkspace.cpp
            calendar/calendarworkspace.h
            calendar/eventeditdialog.cpp
            calendar/eventeditdialog.h
            calendar/meetinglinks.cpp
            calendar/meetinglinks.h
            calendar/monthdelegate.cpp
            calendar/monthdelegate.h
            calendar/monthmodel.cpp
            calendar/monthmodel.h
            calendar/yearview.cpp
            calendar/yearview.h
            calendar/dayview.cpp
            calendar/dayview.h
            calendar/eventtiming.cpp
            calendar/eventtiming.h
            calendar/firstdayofweek.h
            calendar/recurrenceedit.cpp
            calendar/recurrenceedit.h
            calendar/subscribedialog.cpp
            calendar/subscribedialog.h
    )
endif()
if(OPUS_MC_WITH_TASKS)
    target_sources(
        kmailprivate
        PRIVATE
            tasks/taskboard.cpp
            tasks/taskboard.h
            tasks/taskboardview.cpp
            tasks/taskboardview.h
            tasks/taskeditdialog.cpp
            tasks/taskeditdialog.h
            tasks/taskmodel.cpp
            tasks/tasktabledelegate.cpp
            tasks/tasktabledelegate.h
            tasks/tasktablemodel.cpp
            tasks/tasktablemodel.h
            tasks/taskmodel.h
            tasks/taskquickentry.cpp
            tasks/taskquickentry.h
            tasks/tasksworkspace.cpp
            tasks/tasksworkspace.h
    )
endif()
if(OPUS_MC_WITH_NOTES)
    target_sources(
        kmailprivate
        PRIVATE
            notes/notejournal.cpp
            notes/notejournal.h
            notes/notefilter.cpp
            notes/notefilter.h
            notes/notelinks.cpp
            notes/notelinks.h
            notes/notelistmodel.cpp
            notes/notelistmodel.h
            notes/notepreview.cpp
            notes/noteattachments.cpp
            notes/noteattachments.h
            notes/notepreview.h
            notes/notesworkspace.cpp
            notes/notesworkspace.h
            notes/notetags.cpp
            notes/notetags.h
    )
    # Defined in agents/markdownnotes, which is configured after src.
    target_link_libraries(kmailprivate PRIVATE opusmcnotecore)
endif()
if(OPUS_MC_WITH_NEWS)
    target_sources(
        kmailprivate
        PRIVATE
            news/newsarticlebrowser.cpp
            news/newsarticlebrowser.h
            news/newsarticlefiltermodel.cpp
            news/newsarticlefiltermodel.h
            news/newspins.cpp
            news/newspins.h
            news/newssources.cpp
            news/newssources.h
            news/newssubscribedialog.cpp
            news/newssubscribedialog.h
            news/nextcloudnewsaccountdialog.cpp
            news/nextcloudnewsaccountdialog.h
            news/newsnavigation.cpp
            news/newsnavigation.h
            news/newsworkspace.cpp
            news/newsworkspace.h
            news/opml.cpp
            news/opml.h
    )
    # Defined in agents/feedresource and agents/nextcloudnews, which are configured after src.
    target_link_libraries(
        kmailprivate
        PRIVATE
            opusmcfeedcore
            opusmcnextcloudnews
    )
endif()

if(COMPILE_WITH_UNITY_CMAKE_SUPPORT)
    set_target_properties(
        kmailprivate
        PROPERTIES
            UNITY_BUILD
                ON
    )
endif()

generate_export_header(kmailprivate BASE_NAME kmail)
target_link_libraries(
    kmailprivate
    PRIVATE
        Qt::Network
        KF6::KCMUtils
        KF6::I18n
        KF6::WidgetsAddons
        KF6::SonnetUi
        KPim6::Gravatar
        KF6::Mime
        KPim6::AkonadiCore
        KPim6::AkonadiContactWidgets
        KPim6::AkonadiMime
        KPim6::MessageCore
        KPim6::MessageList
        KPim6::MessageComposer
        KPim6::PimCommon
        KPim6::MailCommon
        KPim6::TemplateParser
        KPim6::IdentityManagementWidgets
        KF6::WindowSystem
        KF6::Notifications
        KF6::GuiAddons
        KF6::Crash
        KF6::KIOFileWidgets
        KF6::NotifyConfig
        KF6::Codecs
        KPim6::MailTransport
        KPim6::GAPICore
        KF6::KCMUtils
        KPim6::Libkleo
        KPim6::KSieveUi
        KF6::KIOCore
        KF6::Contacts
        KPim6::PimTextEdit
        KF6::TextCustomEditor
        KPim6::MessageViewer
        KF6::IconThemes
        KF6::IconWidgets
        KF6::XmlGui
        KF6::Completion
        KF6::Bookmarks
        KF6::ItemViews
        KF6::JobWidgets
        KPim6::LdapWidgets
        KPim6::WebEngineViewer
        KF6::GuiAddons
        KF6::TextUtils
        KF6::TextAutoCorrectionWidgets
        KF6::StatusNotifierItem
        LibGpgError::LibGpgError
        ${kmail_userfeedback_LIB}
        KF6::TextAddonsWidgets
        qt6keychain
)
if(TARGET KF6::TextEditTextToSpeech)
    target_link_libraries(kmailprivate PRIVATE KF6::TextEditTextToSpeech)
endif()
if(HAVE_SPEECH_TO_TEXT)
    target_link_libraries(kmailprivate PRIVATE KF6::TextSpeechToText)
endif()

if(KMAIL_HAVE_ACTIVITY_SUPPORT)
    target_link_libraries(kmailprivate PRIVATE KPim6::PimCommonActivities)
endif()

# Nextcloud and ownCloud accounts from KDE Online Accounts (#455).
if(OPUS_MC_WITH_ONLINE_ACCOUNTS)
    target_compile_definitions(kmailprivate PRIVATE OPUS_MC_WITH_ONLINE_ACCOUNTS)
    target_link_libraries(kmailprivate PRIVATE KAccounts6)
endif()

if(KPim6AkonadiSearch_FOUND)
    target_link_libraries(
        kmailprivate
        PRIVATE
            KPim6::AkonadiSearchDebug
            KPim6::AkonadiSearchPIM
    )
endif()

target_include_directories(kmailprivate PUBLIC $<TARGET_PROPERTY:KPim6::MessageList,INTERFACE_INCLUDE_DIRECTORIES>)
target_include_directories(kmailprivate PUBLIC $<TARGET_PROPERTY:KPim6::MessageViewer,INTERFACE_INCLUDE_DIRECTORIES>)
target_include_directories(kmailprivate PUBLIC $<TARGET_PROPERTY:KPim6::MailCommon,INTERFACE_INCLUDE_DIRECTORIES>)

set_target_properties(
    kmailprivate
    PROPERTIES
        VERSION
            ${KDEPIM_LIB_VERSION}
        SOVERSION
            ${KDEPIM_LIB_SOVERSION}
)

########### kcm_kmail ###############
add_library(kcm_kmail_static STATIC)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        kcm_kmail_static
        PRIVATE
            <QObject>
            <QString>
            <QWidget>
            <QVBoxLayout>
            <KLocalizedString>
            <memory>
    )
endif()
target_sources(kcm_kmail_static PRIVATE kcm_kmail.cpp)
target_link_libraries(
    kcm_kmail_static
    kmailprivate
    KF6::KCMUtils
    KF6::Completion
    KF6::I18n
)

kcoreaddons_add_plugin(kcm_kmail_accounts SOURCES configuredialog/kcm_kmail_accounts.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")

target_link_libraries(
    kcm_kmail_accounts
    kcm_kmail_static
    KPim6::AkonadiCore
)

kcoreaddons_add_plugin(kcm_kmail_appearance SOURCES configuredialog/kcm_kmail_appearance.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
target_link_libraries(
    kcm_kmail_appearance
    kcm_kmail_static
    KPim6::AkonadiCore
)

kcoreaddons_add_plugin(kcm_kmail_composer SOURCES configuredialog/kcm_kmail_composer.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
target_link_libraries(
    kcm_kmail_composer
    kcm_kmail_static
    KPim6::AkonadiCore
)

kcoreaddons_add_plugin(kcm_kmail_misc SOURCES configuredialog/kcm_kmail_misc.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
target_link_libraries(
    kcm_kmail_misc
    kcm_kmail_static
    KPim6::AkonadiCore
)

kcoreaddons_add_plugin(kcm_kmail_plugins SOURCES configuredialog/kcm_kmail_plugins.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
target_link_libraries(
    kcm_kmail_plugins
    kcm_kmail_static
    KPim6::AkonadiCore
)

kcoreaddons_add_plugin(kcm_kmail_security SOURCES configuredialog/kcm_kmail_security.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
target_link_libraries(
    kcm_kmail_security
    kcm_kmail_static
    KPim6::AkonadiCore
)

if(HAVE_TEXT_TO_SPEECH_SUPPORT OR HAVE_SPEECH_TO_TEXT)
    kcoreaddons_add_plugin(kcm_kmail_accessibility SOURCES configuredialog/kcm_kmail_accessibility.cpp INSTALL_NAMESPACE "pim6/kcms/kmail")
    target_link_libraries(
        kcm_kmail_accessibility
        kcm_kmail_static
        KPim6::AkonadiCore
    )
endif()

########### KMail executable ###############

add_library(
    opusmcruntimeisolation
    STATIC
    runtimeisolation.cpp
    runtimeisolation.h
)
target_include_directories(opusmcruntimeisolation PRIVATE "${PROJECT_SOURCE_DIR}/packaging/runtime")
target_link_libraries(
    opusmcruntimeisolation
    PUBLIC
        Qt6::Core
    PRIVATE
        KPim6::MailTransport
        KPim6::GAPICore
        qt6keychain
        ${CMAKE_DL_LIBS}
)

add_executable(opus-mc-runtime-check "${PROJECT_SOURCE_DIR}/packaging/runtime/check.cpp")
target_include_directories(opus-mc-runtime-check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(opus-mc-runtime-check PRIVATE opusmcruntimeisolation)
install(TARGETS opus-mc-runtime-check DESTINATION ${KDE_INSTALL_LIBEXECDIR})

set(kmail_SRCS
    main.cpp
    applicationactivation.cpp
    applicationactivation.h
    applicationicon.qrc
    ${kmail_debugcategory_SRCS}
)
ecm_add_app_icon(kmail_SRCS ICONS "${CMAKE_CURRENT_SOURCE_DIR}/icons/sc-apps-io.github.mikepadiernos.opus-mc.svg")
add_executable(kmail ${kmail_SRCS})
set_target_properties(
    kmail
    PROPERTIES
        OUTPUT_NAME
            opus-mc
)

# precompiled headers support
if(ENABLE_PCH)
    target_precompile_headers(
        kmail
        PRIVATE
            <QObject>
            <QString>
            <QStringList>
            <KLocalizedString>
            <memory>
    )
endif()
target_link_libraries(
    kmail
    opusmcruntimeisolation
    Qt::Widgets
    Qt::DBus
    kmailprivate
    KPim6::AkonadiCore
    KPim6::PimCommon
    KF6::I18n
    KPim6::TemplateParser
    KPim6::Libkdepim
    KF6::Crash
    KPim6::WebEngineViewer
    ${kmail_userfeedback_LIB}
    KF6::WindowSystem
    KF6::IconThemes
    KF6::XmlGui
)

if(BUILD_TESTING)
    add_subdirectory(autotests)
    add_subdirectory(tests)
    add_subdirectory(folderarchive/autotests/)
    add_subdirectory(editor/potentialphishingemail/autotests)
    add_subdirectory(editor/warningwidgets/autotests)
    add_subdirectory(sieveimapinterface/tests/)
    add_subdirectory(undosend/autotests/)
    add_subdirectory(job/autotests/)
    add_subdirectory(historyswitchfolder/autotests/)
    add_subdirectory(historyclosedreader/autotests/)
endif()
########### install files ###############
install(
    TARGETS
        kmailprivate
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
    LIBRARY
        NAMELINK_SKIP
)

install(
    TARGETS
        kmail
        ${KDE_INSTALL_TARGETS_DEFAULT_ARGS}
)

install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/settings/kmail.kcfg DESTINATION ${KDE_INSTALL_KCFGDIR})

install(FILES data/kmail2.notifyrc DESTINATION ${KDE_INSTALL_KNOTIFYRCDIR})
install(FILES ${kmail_BINARY_DIR}/src/org.kde.kmail.kmail.xml DESTINATION ${KDE_INSTALL_DBUSINTERFACEDIR})
