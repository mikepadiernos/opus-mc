# SPDX-FileCopyrightText: none
# SPDX-License-Identifier: BSD-3-Clause
set(EXECUTABLE_OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR})
add_definitions(-DTEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
include_directories(
    BEFORE
    ${kmail_SOURCE_DIR}
    ${kmail_BINARY_DIR}
)

find_program(DBUS_RUN_SESSION_EXECUTABLE dbus-run-session REQUIRED)
add_executable(
    applicationactivationtest
    applicationactivationtest.cpp
    ../applicationactivation.cpp
    ../applicationactivation.h
)
target_link_libraries(
    applicationactivationtest
    Qt::Test
    Qt::DBus
)
add_test(
    NAME applicationactivationtest
    COMMAND
        ${DBUS_RUN_SESSION_EXECUTABLE} -- $<TARGET_FILE:applicationactivationtest>
)
ecm_mark_as_test(applicationactivationtest)

add_executable(
    agentactivationtest
    agentactivationtest.cpp
    ../../agents/snoozeagent/job/showmessagejob.cpp
    ../../agents/snoozeagent/job/showmessagejob.h
    ../../agents/followupreminderagent/jobs/followupremindershowmessagejob.cpp
    ../../agents/followupreminderagent/jobs/followupremindershowmessagejob.h
)
target_include_directories(
    agentactivationtest
    PRIVATE
        ${kmail_BINARY_DIR}/agents/snoozeagent
        ${kmail_BINARY_DIR}/agents/followupreminderagent
)
target_link_libraries(
    agentactivationtest
    Qt::Test
    Qt::DBus
    KF6::CoreAddons
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(
    NAME agentactivationtest
    COMMAND
        ${DBUS_RUN_SESSION_EXECUTABLE} -- $<TARGET_FILE:agentactivationtest>
)
ecm_mark_as_test(agentactivationtest)

add_executable(
    messageformattabbartest
    messageformattabbartest.cpp
    ../widgets/messageformattabbar.cpp
    ../widgets/messageformattabbar.h
)
add_test(NAME messageformattabbartest COMMAND messageformattabbartest)
ecm_mark_as_test(messageformattabbartest)
target_link_libraries(
    messageformattabbartest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)

add_executable(
    accentfoldericontest
    accentfoldericontest.cpp
    namedtesticon.h
    ../widgets/accentfoldericon.cpp
    ../widgets/accentfoldericon.h
)
add_test(NAME accentfoldericontest COMMAND accentfoldericontest)
ecm_mark_as_test(accentfoldericontest)
target_link_libraries(
    accentfoldericontest
    Qt::Test
    Qt::Widgets
)

add_executable(
    folderaccordiontest
    folderaccordiontest.cpp
    namedtesticon.h
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../widgets/accentfoldericon.cpp
    ../widgets/accentfoldericon.h
    ../widgets/folderaccordion.cpp
    ../widgets/folderaccordion.h
    ../widgets/folderaccordionheader.cpp
    ../widgets/folderaccordionheader_p.h
    ../widgets/folderaccordionmodel_p.h
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
)
target_link_libraries(
    folderaccordiontest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::AkonadiWidgets
)
add_test(NAME folderaccordiontest COMMAND folderaccordiontest)
ecm_mark_as_test(folderaccordiontest)

add_executable(
    maintoolbaractionstest
    maintoolbaractionstest.cpp
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
)
target_compile_definitions(
    maintoolbaractionstest
    PRIVATE
        KMMAINWIN_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmmainwin.rc"
)
target_link_libraries(
    maintoolbaractionstest
    Qt::Test
    Qt::Widgets
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME maintoolbaractionstest COMMAND maintoolbaractionstest)
ecm_mark_as_test(maintoolbaractionstest)

add_executable(
    sidebarpresentationtest
    sidebarpresentationtest.cpp
    ../configuredialog/sidebarsettingswidget.cpp
    ../configuredialog/sidebarsettingswidget.h
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
    ../widgets/sidebarpresentation.cpp
    ../widgets/sidebarpresentation.h
)
target_compile_definitions(
    sidebarpresentationtest
    PRIVATE
        KMMAINWIN_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmmainwin.rc"
)
target_link_libraries(
    sidebarpresentationtest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME sidebarpresentationtest COMMAND sidebarpresentationtest)
ecm_mark_as_test(sidebarpresentationtest)

add_executable(
    messagelisttoolbarlayouttest
    messagelisttoolbarlayouttest.cpp
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
)
target_link_libraries(
    messagelisttoolbarlayouttest
    Qt::Test
    KF6::ConfigCore
)
add_test(NAME messagelisttoolbarlayouttest COMMAND messagelisttoolbarlayouttest)
ecm_mark_as_test(messagelisttoolbarlayouttest)

add_executable(
    statusfilteractionstest
    statusfilteractionstest.cpp
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/statusfilteractions.cpp
    ../widgets/statusfilteractions.h
)
target_link_libraries(
    statusfilteractionstest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiMime
    KPim6::MessageList
)
add_test(NAME statusfilteractionstest COMMAND statusfilteractionstest)
ecm_mark_as_test(statusfilteractionstest)

add_executable(
    messagelistviewtest
    messagelistviewtest.cpp
    messagelisttestdata.h
    ../widgets/messagelistview.cpp
    ../widgets/messagelistview.h
    ../widgets/classicmessagelist.cpp
    ../widgets/classicmessagelist.h
    ../widgets/opusmessagelist.cpp
    ../widgets/opusmessagelist.h
    ../widgets/opusmessagelistsettings.cpp
    ../widgets/opusmessagelistsettings.h
    ../widgets/opusmessagemodel.cpp
    ../widgets/opusmessagemodel.h
    ../widgets/opusmessagetree.cpp
    ../widgets/opusmessagetree.h
    ../widgets/messagelistfactory.cpp
    ../widgets/messagelistfactory.h
    ../widgets/messagelistsearch.cpp
    ../widgets/messagelistsearch.h
    ../widgets/messageliststate.cpp
    ../widgets/messageliststate.h
    ../widgets/messagelistselection.cpp
    ../widgets/messagelistselection.h
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/searchfieldaction.cpp
    ../widgets/searchfieldaction.h
    ../widgets/searchfieldactions.cpp
    ../widgets/searchfieldactions.h
)
target_link_libraries(
    messagelistviewtest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KF6::Mime
    KPim6::MessageList
    KPim6::MailCommon
)
add_test(NAME messagelistviewtest COMMAND messagelistviewtest)
ecm_mark_as_test(messagelistviewtest)

add_executable(
    opusmessagelisttest
    opusmessagelisttest.cpp
    messagelisttestdata.h
    ../widgets/messagelistview.cpp
    ../widgets/messagelistview.h
    ../widgets/opusmessagelist.cpp
    ../widgets/opusmessagelist.h
    ../widgets/opusmessagelistsettings.cpp
    ../widgets/opusmessagelistsettings.h
    ../widgets/opusmessagemodel.cpp
    ../widgets/opusmessagemodel.h
    ../widgets/opusmessagetree.cpp
    ../widgets/opusmessagetree.h
    ../widgets/messagelistsearch.cpp
    ../widgets/messagelistsearch.h
    ../widgets/messageliststate.cpp
    ../widgets/messageliststate.h
    ../widgets/messagelistselection.cpp
    ../widgets/messagelistselection.h
    ../widgets/searchfieldactions.cpp
    ../widgets/searchfieldactions.h
)
target_link_libraries(
    opusmessagelisttest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KF6::Mime
    KPim6::MessageList
    KPim6::MailCommon
)
add_test(NAME opusmessagelisttest COMMAND opusmessagelisttest)
ecm_mark_as_test(opusmessagelisttest)

add_executable(
    quicksearchtofullsearchtest
    quicksearchtofullsearchtest.cpp
    ../searchdialog/quicksearchtofullsearch.cpp
    ../searchdialog/quicksearchtofullsearch.h
)
target_link_libraries(
    quicksearchtofullsearchtest
    Qt::Test
    KF6::I18n
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::MailCommon
)
add_test(NAME quicksearchtofullsearchtest COMMAND quicksearchtofullsearchtest)
ecm_mark_as_test(quicksearchtofullsearchtest)

add_executable(
    filtertabbartest
    filtertabbartest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../widgets/filtertabbar.cpp
    ../widgets/filtertabbar.h
    ../widgets/statusfilteractions.cpp
    ../widgets/statusfilteractions.h
)
target_link_libraries(
    filtertabbartest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiMime
    KPim6::MessageList
)
add_test(NAME filtertabbartest COMMAND filtertabbartest)
ecm_mark_as_test(filtertabbartest)

add_executable(
    filtertabmemorytest
    filtertabmemorytest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../widgets/filtertabbar.cpp
    ../widgets/filtertabbar.h
    ../widgets/filtertabmemory.cpp
    ../widgets/filtertabmemory.h
    ../widgets/statusfilteractions.cpp
    ../widgets/statusfilteractions.h
)
target_link_libraries(
    filtertabmemorytest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiMime
    KPim6::MessageList
)
add_test(NAME filtertabmemorytest COMMAND filtertabmemorytest)
ecm_mark_as_test(filtertabmemorytest)

add_executable(
    searchfieldactionstest
    searchfieldactionstest.cpp
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/searchfieldaction.cpp
    ../widgets/searchfieldaction.h
    ../widgets/searchfieldactions.cpp
    ../widgets/searchfieldactions.h
)
target_link_libraries(
    searchfieldactionstest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KPim6::MessageList
)
add_test(NAME searchfieldactionstest COMMAND searchfieldactionstest)
ecm_mark_as_test(searchfieldactionstest)

add_executable(
    messagelistspacingtest
    messagelistspacingtest.cpp
    ../widgets/messagelistspacing.cpp
    ../widgets/messagelistspacing.h
)
target_link_libraries(
    messagelistspacingtest
    Qt::Test
    Qt::Widgets
)
add_test(NAME messagelistspacingtest COMMAND messagelistspacingtest)
ecm_mark_as_test(messagelistspacingtest)

add_executable(
    plasmaaccenttest
    plasmaaccenttest.cpp
    ../widgets/plasmaaccent.cpp
    ../widgets/plasmaaccent.h
)
target_link_libraries(
    plasmaaccenttest
    Qt::Test
    Qt::Widgets
    KF6::ColorScheme
    KF6::ConfigCore
    KF6::ConfigGui
    KF6::GuiAddons
)
add_test(NAME plasmaaccenttest COMMAND plasmaaccenttest)
ecm_mark_as_test(plasmaaccenttest)

add_executable(
    accentselectionstyletest
    accentselectionstyletest.cpp
    ../widgets/accentselectionstyle.cpp
    ../widgets/accentselectionstyle.h
    ../widgets/plasmaaccent.cpp
    ../widgets/plasmaaccent.h
    ../widgets/stylechain.h
)
target_link_libraries(
    accentselectionstyletest
    Qt::Test
    Qt::Widgets
    KF6::ColorScheme
    KF6::ConfigCore
    KF6::ConfigGui
    KF6::GuiAddons
)
add_test(NAME accentselectionstyletest COMMAND accentselectionstyletest)
ecm_mark_as_test(accentselectionstyletest)

add_executable(
    senderavatartest
    senderavatartest.cpp
    ../widgets/senderavatar.cpp
    ../widgets/senderavatar.h
)
target_link_libraries(
    senderavatartest
    Qt::Test
    Qt::Gui
)
add_test(NAME senderavatartest COMMAND senderavatartest)
ecm_mark_as_test(senderavatartest)

add_executable(
    senderavatarstriptest
    senderavatarstriptest.cpp
    ../widgets/senderavatar.cpp
    ../widgets/senderavatar.h
    ../widgets/senderavatarstrip.cpp
    ../widgets/senderavatarstrip.h
)
target_link_libraries(
    senderavatarstriptest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME senderavatarstriptest COMMAND senderavatarstriptest)
ecm_mark_as_test(senderavatarstriptest)

add_executable(
    messagelisttoolbareditortest
    messagelisttoolbareditortest.cpp
    ../widgets/messagelisttoolbareditor.cpp
    ../widgets/messagelisttoolbareditor.h
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
)
target_link_libraries(
    messagelisttoolbareditortest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
)
add_test(NAME messagelisttoolbareditortest COMMAND messagelisttoolbareditortest)
ecm_mark_as_test(messagelisttoolbareditortest)

add_executable(
    messagelisttoolbartest
    messagelisttoolbartest.cpp
    ../widgets/messagelisttoolbareditor.cpp
    ../widgets/messagelisttoolbareditor.h
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/messagelisttoolbar.cpp
    ../widgets/messagelisttoolbar.h
)
target_link_libraries(
    messagelisttoolbartest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
)
add_test(NAME messagelisttoolbartest COMMAND messagelisttoolbartest)
ecm_mark_as_test(messagelisttoolbartest)

add_executable(
    searchfilterssettingswidgettest
    searchfilterssettingswidgettest.cpp
    ../configuredialog/searchfilterssettingswidget.cpp
    ../configuredialog/searchfilterssettingswidget.h
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../widgets/filtertabbar.cpp
    ../widgets/filtertabbar.h
    ../widgets/messagelisttoolbar.cpp
    ../widgets/messagelisttoolbar.h
    ../widgets/messagelisttoolbareditor.cpp
    ../widgets/messagelisttoolbareditor.h
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/statusfilteractions.cpp
    ../widgets/statusfilteractions.h
)
target_include_directories(searchfilterssettingswidgettest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(
    searchfilterssettingswidgettest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
    KPim6::AkonadiMime
    KPim6::MessageList
)
add_test(NAME searchfilterssettingswidgettest COMMAND searchfilterssettingswidgettest)
ecm_mark_as_test(searchfilterssettingswidgettest)

add_executable(
    searchfieldactiontest
    searchfieldactiontest.cpp
    ../widgets/messagelisttoolbarlayout.cpp
    ../widgets/messagelisttoolbarlayout.h
    ../widgets/searchfieldaction.cpp
    ../widgets/searchfieldaction.h
)
target_link_libraries(
    searchfieldactiontest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
)
add_test(NAME searchfieldactiontest COMMAND searchfieldactiontest)
ecm_mark_as_test(searchfieldactiontest)

add_executable(
    areavisibilitytest
    areavisibilitytest.cpp
    ../configuredialog/areavisibilitysettingswidget.cpp
    ../configuredialog/areavisibilitysettingswidget.h
    ../configuredialog/windowtoolbarssettingswidget.cpp
    ../configuredialog/windowtoolbarssettingswidget.h
    ../widgets/areashortcuts.cpp
    ../widgets/areashortcuts.h
    ../widgets/sidebarpresentation.cpp
    ../widgets/sidebarpresentation.h
)
target_compile_definitions(
    areavisibilitytest
    PRIVATE
        KMMAINWIN_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmmainwin.rc"
        KMAIL_PART_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmail_part.rc"
        KMCOMPOSER_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmcomposerui.rc"
        KMREADER_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmreadermainwin.rc"
)
target_link_libraries(
    areavisibilitytest
    Qt::Test
    Qt::Widgets
    KF6::ConfigWidgets
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME areavisibilitytest COMMAND areavisibilitytest)
ecm_mark_as_test(areavisibilitytest)

add_executable(mainmenutest mainmenutest.cpp)
target_compile_definitions(mainmenutest PRIVATE KMMAINWIN_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmmainwin.rc")
target_link_libraries(mainmenutest Qt::Test)
add_test(NAME mainmenutest COMMAND mainmenutest)
ecm_mark_as_test(mainmenutest)

add_executable(
    iconnormalizertest
    iconnormalizertest.cpp
    ../configuredialog/iconnormalizationsettingswidget.cpp
    ../configuredialog/iconnormalizationsettingswidget.h
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
)
target_link_libraries(
    iconnormalizertest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME iconnormalizertest COMMAND iconnormalizertest)
ecm_mark_as_test(iconnormalizertest)

add_executable(
    linevisibilitystyletest
    linevisibilitystyletest.cpp
    ../widgets/linevisibilitystyle.cpp
    ../widgets/linevisibilitystyle.h
    ../widgets/stylechain.h
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
)
target_link_libraries(
    linevisibilitystyletest
    Qt::Test
    Qt::Widgets
)
add_test(NAME linevisibilitystyletest COMMAND linevisibilitystyletest)
ecm_mark_as_test(linevisibilitystyletest)

add_executable(
    foldericonsizetest
    foldericonsizetest.cpp
    ../widgets/foldericonsize.cpp
    ../widgets/foldericonsize.h
)
target_link_libraries(
    foldericonsizetest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
)
add_test(NAME foldericonsizetest COMMAND foldericonsizetest)
ecm_mark_as_test(foldericonsizetest)

add_executable(
    folderheadermenutest
    folderheadermenutest.cpp
    ../widgets/folderheadermenu.cpp
    ../widgets/folderheadermenu.h
)
target_link_libraries(
    folderheadermenutest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KPim6::AkonadiWidgets
)
add_test(NAME folderheadermenutest COMMAND folderheadermenutest)
ecm_mark_as_test(folderheadermenutest)

add_executable(
    settingspagelisttest
    settingspagelisttest.cpp
    ../configuredialog/settingspagelist.cpp
    ../configuredialog/settingspagelist.h
    ../configuredialog/sidebarsettingswidget.cpp
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
    ../configuredialog/sidebarsettingswidget.h
    ../widgets/sidebarpresentation.cpp
    ../widgets/sidebarpresentation.h
)
target_compile_definitions(settingspagelisttest PRIVATE KMAIL_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(
    settingspagelisttest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME settingspagelisttest COMMAND settingspagelisttest)
ecm_mark_as_test(settingspagelisttest)

add_executable(
    featureworkspacestacktest
    featureworkspacestacktest.cpp
    ../widgets/featureworkspacestack.cpp
    ../widgets/featureworkspacestack.h
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
)
target_link_libraries(
    featureworkspacestacktest
    Qt::Test
    Qt::Widgets
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME featureworkspacestacktest COMMAND featureworkspacestacktest)
ecm_mark_as_test(featureworkspacestacktest)

add_executable(
    featureregistrytest
    featureregistrytest.cpp
    ../features/featureregistry.cpp
    ../features/featureregistry.h
    ../widgets/featureworkspacestack.cpp
    ../widgets/featureworkspacestack.h
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
)
target_include_directories(featureregistrytest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(
    featureregistrytest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME featureregistrytest COMMAND featureregistrytest)
ecm_mark_as_test(featureregistrytest)

add_executable(
    folderrolestest
    folderrolestest.cpp
    ../widgets/folderroles.cpp
    ../widgets/folderroles.h
)
target_link_libraries(
    folderrolestest
    Qt::Test
    Qt::Gui
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(NAME folderrolestest COMMAND folderrolestest)
ecm_mark_as_test(folderrolestest)

add_executable(
    expirefolderactiontest
    expirefolderactiontest.cpp
    ../widgets/expirefolderaction.cpp
    ../widgets/expirefolderaction.h
)
target_link_libraries(
    expirefolderactiontest
    Qt::Test
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(NAME expirefolderactiontest COMMAND expirefolderactiontest)
ecm_mark_as_test(expirefolderactiontest)

add_executable(
    mailservicemessagetest
    mailservicemessagetest.cpp
    ../mailservicemessage.cpp
    ../mailservicemessage.h
)
target_link_libraries(
    mailservicemessagetest
    Qt::Test
    KF6::Mime
)
add_test(NAME mailservicemessagetest COMMAND mailservicemessagetest)
ecm_mark_as_test(mailservicemessagetest)

add_executable(
    composersendhowtest
    composersendhowtest.cpp
    ../editor/composersendhow.h
)
target_link_libraries(composersendhowtest Qt::Test)
add_test(NAME composersendhowtest COMMAND composersendhowtest)
ecm_mark_as_test(composersendhowtest)

add_executable(
    searchfolderresulttest
    searchfolderresulttest.cpp
    ../searchdialog/searchfolderresult.cpp
    ../searchdialog/searchfolderresult.h
)
target_link_libraries(
    searchfolderresulttest
    Qt::Test
    KPim6::AkonadiCore
)
add_test(NAME searchfolderresulttest COMMAND searchfolderresulttest)
ecm_mark_as_test(searchfolderresulttest)

add_executable(
    temporaryattachmentcleanuptest
    temporaryattachmentcleanuptest.cpp
    ../temporaryattachmentcleanup.cpp
    ../temporaryattachmentcleanup.h
)
target_link_libraries(temporaryattachmentcleanuptest Qt::Test)
add_test(NAME temporaryattachmentcleanuptest COMMAND temporaryattachmentcleanuptest)
ecm_mark_as_test(temporaryattachmentcleanuptest)

add_executable(
    accountlistmodeltest
    accountlistmodeltest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../accounts/accountlistmodel.cpp
    ../accounts/accountlistmodel.h
    ../accounts/accountsync.cpp
    ../accounts/accountsync.h
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
)
target_include_directories(accountlistmodeltest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(
    accountlistmodeltest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::XmlGui
)
add_test(NAME accountlistmodeltest COMMAND accountlistmodeltest)
ecm_mark_as_test(accountlistmodeltest)

add_executable(
    columnnavigatortest
    columnnavigatortest.cpp
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
)
target_link_libraries(
    columnnavigatortest
    Qt::Test
    Qt::Widgets
)
add_test(NAME columnnavigatortest COMMAND columnnavigatortest)
ecm_mark_as_test(columnnavigatortest)

add_executable(
    navigationlettersdialogtest
    navigationlettersdialogtest.cpp
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
    ../widgets/navigationlettersdialog.cpp
    ../widgets/navigationlettersdialog.h
)
target_link_libraries(
    navigationlettersdialogtest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME navigationlettersdialogtest COMMAND navigationlettersdialogtest)
ecm_mark_as_test(navigationlettersdialogtest)

add_executable(
    featureselectortest
    featureselectortest.cpp
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
    ../widgets/featureselector.cpp
    ../widgets/featureselector.h
)
target_link_libraries(
    featureselectortest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME featureselectortest COMMAND featureselectortest)
ecm_mark_as_test(featureselectortest)

add_executable(
    attachmentcolumntest
    attachmentcolumntest.cpp
    ../widgets/attachmentcolumn.cpp
    ../widgets/attachmentcolumn.h
)
target_link_libraries(
    attachmentcolumntest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME attachmentcolumntest COMMAND attachmentcolumntest)
ecm_mark_as_test(attachmentcolumntest)

add_executable(
    foldercolumnstest
    foldercolumnstest.cpp
    ../widgets/foldercolumns.cpp
    ../widgets/foldercolumns.h
)
target_link_libraries(
    foldercolumnstest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME foldercolumnstest COMMAND foldercolumnstest)
ecm_mark_as_test(foldercolumnstest)

# Folder columns as Mail has them: the accordion over an Akonadi folder view, and the navigator.
add_executable(
    foldercolumnsnavigationtest
    foldercolumnsnavigationtest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../widgets/accentfoldericon.cpp
    ../widgets/accentfoldericon.h
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
    ../widgets/folderaccordion.cpp
    ../widgets/folderaccordion.h
    ../widgets/folderaccordionheader.cpp
    ../widgets/folderaccordionheader_p.h
    ../widgets/folderaccordionmodel_p.h
    ../widgets/foldercolumns.cpp
    ../widgets/foldercolumns.h
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
)
target_link_libraries(
    foldercolumnsnavigationtest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::AkonadiWidgets
)
add_test(NAME foldercolumnsnavigationtest COMMAND foldercolumnsnavigationtest)
ecm_mark_as_test(foldercolumnsnavigationtest)

# The other features' accordions: counts, Show, the toggle, and the keys (#556).
add_executable(
    featureaccordiontest
    featureaccordiontest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
    ../accounts/accountnames.cpp
    ../accounts/accountnames.h
    ../widgets/accentfoldericon.cpp
    ../widgets/accentfoldericon.h
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
    ../widgets/featureaccordion.cpp
    ../widgets/featureaccordion.h
    ../widgets/folderaccordion.cpp
    ../widgets/folderaccordion.h
    ../widgets/folderaccordionheader.cpp
    ../widgets/folderaccordionheader_p.h
    ../widgets/folderaccordionmodel_p.h
    ../widgets/iconnormalizationstyle.cpp
    ../widgets/iconnormalizationstyle.h
    ../widgets/iconnormalizer.cpp
    ../widgets/iconnormalizer.h
    ../widgets/pinnedviews.cpp
    ../widgets/pinnedviews.h
)
target_link_libraries(
    featureaccordiontest
    Qt::Test
    Qt::Widgets
    Qt::DBus
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KPim6::AkonadiCore
    KPim6::AkonadiMime
    KPim6::AkonadiWidgets
)
add_test(NAME featureaccordiontest COMMAND featureaccordiontest)
ecm_mark_as_test(featureaccordiontest)

add_executable(
    messagecontactstest
    messagecontactstest.cpp
    ../widgets/columnnavigator.cpp
    ../widgets/columnnavigator.h
    ../widgets/messagecontacts.cpp
    ../widgets/messagecontacts.h
    ../widgets/messagecontactsselector.cpp
    ../widgets/messagecontactsselector.h
)
target_link_libraries(
    messagecontactstest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME messagecontactstest COMMAND messagecontactstest)
ecm_mark_as_test(messagecontactstest)

add_executable(
    contactmenuactionstest
    contactmenuactionstest.cpp
    ../contacts/contactmenuactions.cpp
    ../contacts/contactmenuactions.h
)
target_link_libraries(
    contactmenuactionstest
    Qt::Test
    KPim6::AkonadiCore
)
add_test(NAME contactmenuactionstest COMMAND contactmenuactionstest)
ecm_mark_as_test(contactmenuactionstest)

add_executable(
    statusindicatorstest
    statusindicatorstest.cpp
    ../widgets/statusindicators.cpp
    ../widgets/statusindicators.h
)
target_link_libraries(
    statusindicatorstest
    Qt::Test
    Qt::Widgets
    KF6::I18n
)
add_test(NAME statusindicatorstest COMMAND statusindicatorstest)
ecm_mark_as_test(statusindicatorstest)

add_executable(
    statusmessagelabeltest
    statusmessagelabeltest.cpp
    ../widgets/statusmessagelabel.cpp
    ../widgets/statusmessagelabel.h
)
target_link_libraries(
    statusmessagelabeltest
    Qt::Test
    Qt::Widgets
)
add_test(NAME statusmessagelabeltest COMMAND statusmessagelabeltest)
ecm_mark_as_test(statusmessagelabeltest)

add_executable(
    accountsynctest
    accountsynctest.cpp
    ../accounts/accountsync.cpp
    ../accounts/accountsync.h
)
target_link_libraries(
    accountsynctest
    Qt::Test
    KF6::ConfigCore
    KF6::I18n
)
add_test(NAME accountsynctest COMMAND accountsynctest)
ecm_mark_as_test(accountsynctest)

add_executable(
    pendingkeystest
    pendingkeystest.cpp
    ../widgets/pendingkeys.cpp
    ../widgets/pendingkeys.h
)
target_link_libraries(
    pendingkeystest
    Qt::Test
    Qt::Widgets
)
add_test(NAME pendingkeystest COMMAND pendingkeystest)
ecm_mark_as_test(pendingkeystest)

add_executable(
    operationlogtest
    operationlogtest.cpp
    ../operations/operationlog.cpp
    ../operations/operationlog.h
)
target_link_libraries(
    operationlogtest
    Qt::Test
    Qt::Gui
    KF6::CoreAddons
    KF6::I18n
)
add_test(NAME operationlogtest COMMAND operationlogtest)
ecm_mark_as_test(operationlogtest)

add_executable(
    operationdetailsdialogtest
    operationdetailsdialogtest.cpp
    ../operations/operationdetailsdialog.cpp
    ../operations/operationdetailsdialog.h
    ../operations/operationlog.cpp
    ../operations/operationlog.h
)
target_link_libraries(
    operationdetailsdialogtest
    Qt::Test
    Qt::Widgets
    KF6::CoreAddons
    KF6::I18n
)
add_test(NAME operationdetailsdialogtest COMMAND operationdetailsdialogtest)
ecm_mark_as_test(operationdetailsdialogtest)

add_executable(
    changejournaltest
    changejournaltest.cpp
    ../accounts/changejournal.cpp
    ../accounts/changejournal.h
)
target_link_libraries(
    changejournaltest
    Qt::Test
    KPim6::AkonadiCore
)
add_test(NAME changejournaltest COMMAND changejournaltest)
ecm_mark_as_test(changejournaltest)

add_executable(
    nextcloudsignintest
    nextcloudsignintest.cpp
    ../accounts/nextcloudsignin.cpp
    ../accounts/nextcloudsignin.h
)
target_link_libraries(
    nextcloudsignintest
    Qt::Test
    Qt::Network
    KF6::I18n
)
add_test(NAME nextcloudsignintest COMMAND nextcloudsignintest)
ecm_mark_as_test(nextcloudsignintest)

# Built without KAccounts: the parts that need no Online Accounts service.
add_executable(
    onlineaccountstest
    onlineaccountstest.cpp
    ../accounts/onlineaccounts.cpp
    ../accounts/onlineaccounts.h
    ../accounts/nextcloudsignin.cpp
    ../accounts/nextcloudsignin.h
)
target_link_libraries(
    onlineaccountstest
    Qt::Test
    Qt::Network
    KF6::I18n
)
add_test(NAME onlineaccountstest COMMAND onlineaccountstest)
ecm_mark_as_test(onlineaccountstest)

add_executable(
    googleaccountdialogtest
    googleaccountdialogtest.cpp
    ../accounts/googleaccountdialog.cpp
    ../accounts/googleaccountdialog.h
    ../accounts/googleaccountsetup.cpp
    ../accounts/googleaccountsetup.h
)
target_link_libraries(
    googleaccountdialogtest
    Qt::Test
    Qt::Widgets
    Qt::DBus
    KF6::ConfigCore
    KF6::I18n
    KPim6::AkonadiCore
    KPim6::IdentityManagementCore
    KPim6::MailTransport
)
add_test(NAME googleaccountdialogtest COMMAND googleaccountdialogtest)
ecm_mark_as_test(googleaccountdialogtest)

add_executable(
    googlesignindialogtest
    googlesignindialogtest.cpp
    ../accounts/googleaccountsetup.cpp
    ../accounts/googleaccountsetup.h
    ../accounts/googlemailsignin.cpp
    ../accounts/googlemailsignin.h
    ../accounts/googlesignindialog.cpp
    ../accounts/googlesignindialog.h
)
target_link_libraries(
    googlesignindialogtest
    Qt::Test
    Qt::Widgets
    Qt::DBus
    KF6::ConfigCore
    KF6::I18n
    KPim6::AkonadiCore
    KPim6::GAPICore
    KPim6::IdentityManagementCore
    KPim6::MailTransport
)
add_test(NAME googlesignindialogtest COMMAND googlesignindialogtest)
ecm_mark_as_test(googlesignindialogtest)

add_executable(
    nextcloudaccountdialogtest
    nextcloudaccountdialogtest.cpp
    ../accounts/nextcloudaccountdialog.cpp
    ../accounts/nextcloudaccountdialog.h
    ../accounts/nextcloudsignin.cpp
    ../accounts/nextcloudsignin.h
)
target_link_libraries(
    nextcloudaccountdialogtest
    Qt::Test
    Qt::Widgets
    Qt::Network
    KF6::I18n
)
add_test(NAME nextcloudaccountdialogtest COMMAND nextcloudaccountdialogtest)
ecm_mark_as_test(nextcloudaccountdialogtest)

add_executable(
    conflictreporttest
    conflictreporttest.cpp
    ../accounts/conflictreport.cpp
    ../accounts/conflictreport.h
)
target_link_libraries(conflictreporttest Qt::Test)
add_test(NAME conflictreporttest COMMAND conflictreporttest)
ecm_mark_as_test(conflictreporttest)

add_executable(
    accountcolorstest
    accountcolorstest.cpp
    ../accounts/accountcolors.cpp
    ../accounts/accountcolors.h
)
target_include_directories(accountcolorstest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(
    accountcolorstest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
)
add_test(NAME accountcolorstest COMMAND accountcolorstest)
ecm_mark_as_test(accountcolorstest)

add_executable(
    featuresettingswidgettest
    featuresettingswidgettest.cpp
    ../configuredialog/featuresettingswidget.cpp
    ../configuredialog/featuresettingswidget.h
    ../features/featureregistry.cpp
    ../features/featureregistry.h
    ../widgets/featureworkspacestack.cpp
    ../widgets/featureworkspacestack.h
    ../widgets/maintoolbaractions.cpp
    ../widgets/maintoolbaractions.h
)
target_include_directories(featuresettingswidgettest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/..")
target_link_libraries(
    featuresettingswidgettest
    Qt::Test
    Qt::Widgets
    KF6::ConfigCore
    KF6::I18n
    KF6::WidgetsAddons
    KF6::XmlGui
)
add_test(NAME featuresettingswidgettest COMMAND featuresettingswidgettest)
ecm_mark_as_test(featuresettingswidgettest)

########### dbus test ###############
add_executable(
    displaymessageformatactionmenutest
    displaymessageformatactionmenutest.cpp
    displaymessageformatactionmenutest.h
)
add_test(NAME displaymessageformatactionmenutest COMMAND displaymessageformatactionmenutest)
ecm_mark_as_test(displaymessageformatactionmenutest)
target_link_libraries(
    displaymessageformatactionmenutest
    Qt::Test
    KPim6::MessageViewer
    KF6::I18n
    kmailprivate
)

#####
add_executable(
    identityaddvcarddialogtest
    identityaddvcarddialogtest.cpp
    identityaddvcarddialogtest.h
)
ecm_mark_as_test(identityaddvcarddialogtest)
target_link_libraries(
    identityaddvcarddialogtest
    Qt::Test
    Qt::Widgets
    KF6::KIOWidgets
    KF6::I18n
    kmailprivate
)

#####
add_executable(
    createfollowupreminderonexistingmessagejobtest
    createfollowupreminderonexistingmessagejobtest.cpp
    createfollowupreminderonexistingmessagejobtest.h
)
ecm_mark_as_test(createfollowupreminderonexistingmessagejobtest)
target_link_libraries(
    createfollowupreminderonexistingmessagejobtest
    Qt::Test
    Qt::Widgets
    KPim6::AkonadiCore
    KF6::Mime
    KPim6::MessageComposer
    kmailprivate
)
#####

add_executable(
    cryptostateindicatorwidgettest
    cryptostateindicatorwidgettest.cpp
    cryptostateindicatorwidgettest.h
)
add_test(NAME cryptostateindicatorwidgettest COMMAND cryptostateindicatorwidgettest)
ecm_mark_as_test(cryptostateindicatorwidgettest)
target_link_libraries(
    cryptostateindicatorwidgettest
    Qt::Test
    Qt::Widgets
    KF6::I18n
    kmailprivate
)
#####

add_executable(
    encryptionstatetest
    encryptionstatetest.cpp
    encryptionstatetest.h
)
add_test(NAME encryptionstatetest COMMAND encryptionstatetest)
ecm_mark_as_test(encryptionstatetest)
target_link_libraries(
    encryptionstatetest
    Qt::Test
    kmailprivate
)

add_executable(
    kactionmenutransporttest
    kactionmenutransporttest.cpp
    kactionmenutransporttest.h
)
add_test(NAME kactionmenutransporttest COMMAND kactionmenutransporttest)
ecm_mark_as_test(kactionmenutransporttest)
target_link_libraries(
    kactionmenutransporttest
    Qt::Test
    KPim6::AkonadiMime
    KF6::WidgetsAddons
    KF6::I18n
    kmailprivate
)

add_akonadi_isolated_test(SOURCE kmcomposerwintest.cpp LINK_LIBRARIES
    Qt::Test
    KPim6::IdentityManagementWidgets
    KPim6::Libkleo
    KPim6::MessageComposer
    KPim6::TemplateParser
    KF6::XmlGui
    Qt::Widgets
    KF6::I18n
    kmailprivate
    KF6::Codecs
)

add_akonadi_isolated_test(SOURCE tagselectdialogtest.cpp LINK_LIBRARIES
    kmailprivate
    KPim6::MailCommon
    KPim6::Libkdepim
    KF6::ItemViews
    KPim6::TemplateParser
    KF6::XmlGui
    KF6::I18n
)

add_akonadi_isolated_test(SOURCE kmcommandstest.cpp LINK_LIBRARIES
    Qt::Test
    Qt::Widgets
    KPim6::AkonadiCore
    KF6::XmlGui
    KF6::Bookmarks
    KF6::Contacts
    KF6::I18n
    KPim6::IdentityManagementCore
    KF6::KIOCore
    KF6::KIOFileWidgets
    KPim6::Libkleo
    KPim6::MessageComposer
    KPim6::MessageList
    KPim6::MessageViewer
    KPim6::MailCommon
    KPim6::AkonadiMime
    KPim6::Libkdepim
    KPim6::TemplateParser
    kmailprivate
)

add_executable(
    commandlineinfotest
    commandlineinfotest.cpp
    commandlineinfotest.h
)
add_test(NAME commandlineinfotest COMMAND commandlineinfotest)
ecm_mark_as_test(commandlineinfotest)
target_link_libraries(
    commandlineinfotest
    Qt::Test
    KPim6::AkonadiMime
    KF6::WidgetsAddons
    KF6::I18n
    kmailprivate
)

add_executable(
    snoozemenutest
    snoozemenutest.cpp
    snoozemenutest.h
)
add_test(NAME snoozemenutest COMMAND snoozemenutest)
ecm_mark_as_test(snoozemenutest)
target_link_libraries(
    snoozemenutest
    Qt::Test
    KF6::WidgetsAddons
    kmailprivate
)

add_executable(
    snoozefilterproxymodeltest
    snoozefilterproxymodeltest.cpp
    snoozefilterproxymodeltest.h
)
add_test(NAME snoozefilterproxymodeltest COMMAND snoozefilterproxymodeltest)
ecm_mark_as_test(snoozefilterproxymodeltest)
target_link_libraries(
    snoozefilterproxymodeltest
    Qt::Test
    KPim6::AkonadiCore
    KPim6::MailCommon
    kmailprivate
)

add_executable(
    signaturerichtexteditortest
    signaturerichtexteditortest.cpp
    signaturerichtexteditortest.h
    ../identity/signaturerichtexteditor.cpp
)
add_test(NAME signaturerichtexteditortest COMMAND signaturerichtexteditortest)
ecm_mark_as_test(signaturerichtexteditortest)
target_include_directories(signaturerichtexteditortest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(
    signaturerichtexteditortest
    Qt::Test
    KPim6::IdentityManagementCore
    KPim6::PimTextEdit
    KF6::XmlGui
)

if(OPUS_MC_WITH_CONTACTS_WORKSPACE)
    add_executable(
        contacthandoffstest
        contacthandoffstest.cpp
        ../contacts/contacthandoffs.cpp
        ../contacts/contacthandoffs.h
    )
    target_link_libraries(
        contacthandoffstest
        Qt::Test
        KF6::Contacts
    )
    add_test(NAME contacthandoffstest COMMAND contacthandoffstest)
    ecm_mark_as_test(contacthandoffstest)

    add_executable(
        vcardtransfertest
        vcardtransfertest.cpp
        ../contacts/vcardtransfer.cpp
        ../contacts/vcardtransfer.h
    )
    target_link_libraries(
        vcardtransfertest
        Qt::Test
        KF6::Contacts
    )
    add_test(NAME vcardtransfertest COMMAND vcardtransfertest)
    ecm_mark_as_test(vcardtransfertest)

    add_executable(
        contactduplicatestest
        contactduplicatestest.cpp
        ../contacts/contactduplicates.cpp
        ../contacts/contactduplicates.h
    )
    target_link_libraries(
        contactduplicatestest
        Qt::Test
        KF6::Contacts
    )
    add_test(NAME contactduplicatestest COMMAND contactduplicatestest)
    ecm_mark_as_test(contactduplicatestest)

    add_executable(
        contactdestinationstest
        contactdestinationstest.cpp
        ../contacts/contactdestinations.cpp
        ../contacts/contactdestinations.h
    )
    target_link_libraries(
        contactdestinationstest
        Qt::Test
        Qt::Gui
        KF6::I18n
        KPim6::AkonadiCore
    )
    add_test(NAME contactdestinationstest COMMAND contactdestinationstest)
    ecm_mark_as_test(contactdestinationstest)

    add_executable(
        contactfavoritestest
        contactfavoritestest.cpp
        ../contacts/contactfavorites.cpp
        ../contacts/contactfavorites.h
    )
    target_link_libraries(
        contactfavoritestest
        Qt::Test
        Qt::Gui
        KPim6::AkonadiCore
    )
    add_test(NAME contactfavoritestest COMMAND contactfavoritestest)
    ecm_mark_as_test(contactfavoritestest)
endif()

add_executable(
    localfirstproxymodeltest
    localfirstproxymodeltest.cpp
    ../accounts/localfirstproxymodel.cpp
    ../accounts/localfirstproxymodel.h
)
target_link_libraries(
    localfirstproxymodeltest
    Qt::Test
    Qt::Gui
    KPim6::AkonadiCore
)
add_test(NAME localfirstproxymodeltest COMMAND localfirstproxymodeltest)
ecm_mark_as_test(localfirstproxymodeltest)

if(OPUS_MC_WITH_CALENDAR OR OPUS_MC_WITH_TASKS)
    add_executable(
        sourcelabelmodeltest
        sourcelabelmodeltest.cpp
        ../calendar/sourcelabelmodel.cpp
        ../calendar/sourcelabelmodel.h
    )
    target_link_libraries(
        sourcelabelmodeltest
        Qt::Test
        Qt::Gui
        KF6::I18n
        KPim6::AkonadiCore
    )
    add_test(NAME sourcelabelmodeltest COMMAND sourcelabelmodeltest)
    ecm_mark_as_test(sourcelabelmodeltest)

    # Check box choices that survive a resync and a restart, and hidden
    # calendars and accounts.
    add_executable(
        calendarsourcestest
        calendarsourcestest.cpp
        ../calendar/calendarsourcefiltermodel.cpp
        ../calendar/calendarsourcefiltermodel.h
        ../calendar/calendarsources.cpp
        ../calendar/calendarsources.h
        ../calendar/sourcelabelmodel.cpp
        ../calendar/sourcelabelmodel.h
        ../accounts/localfirstproxymodel.cpp
        ../accounts/localfirstproxymodel.h
        ../accounts/localsources.cpp
        ../accounts/localsources.h
    )
    target_include_directories(calendarsourcestest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
    target_link_libraries(
        calendarsourcestest
        Qt::Test
        Qt::DBus
        Qt::Widgets
        KF6::ConfigCore
        KF6::I18n
        KPim6::AkonadiCore
        KPim6::AkonadiCalendar
    )
    add_test(NAME calendarsourcestest COMMAND calendarsourcestest)
    ecm_mark_as_test(calendarsourcestest)
endif()

if(OPUS_MC_WITH_CALENDAR)
    add_executable(
        agendamodeltest
        agendamodeltest.cpp
        ../calendar/agendamodel.cpp
        ../calendar/agendamodel.h
    )
    target_link_libraries(
        agendamodeltest
        Qt::Test
        Qt::Gui
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME agendamodeltest COMMAND agendamodeltest)
    ecm_mark_as_test(agendamodeltest)

    add_executable(
        invitationstest
        invitationstest.cpp
        ../calendar/invitations.cpp
        ../calendar/invitations.h
    )
    target_link_libraries(
        invitationstest
        Qt::Test
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME invitationstest COMMAND invitationstest)
    ecm_mark_as_test(invitationstest)

    add_executable(
        eventeditdialogtest
        eventeditdialogtest.cpp
        ../calendar/eventeditdialog.cpp
        ../calendar/eventeditdialog.h
        ../calendar/eventreminders.cpp
        ../calendar/eventreminders.h
        ../calendar/invitations.cpp
        ../calendar/invitations.h
        ../calendar/repeatrule.cpp
        ../calendar/repeatrule.h
    )
    target_link_libraries(
        eventeditdialogtest
        Qt::Test
        Qt::Widgets
        KF6::Codecs
        KF6::I18n
        KF6::CalendarCore
        KF6::WidgetsAddons
        KPim6::AkonadiCore
    )
    add_test(NAME eventeditdialogtest COMMAND eventeditdialogtest)
    ecm_mark_as_test(eventeditdialogtest)

    add_executable(
        monthmodeltest
        monthmodeltest.cpp
        ../calendar/monthmodel.cpp
        ../calendar/monthmodel.h
    )
    target_link_libraries(
        monthmodeltest
        Qt::Test
        Qt::Gui
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME monthmodeltest COMMAND monthmodeltest)
    ecm_mark_as_test(monthmodeltest)

    add_executable(
        yearviewtest
        yearviewtest.cpp
        ../calendar/yearview.cpp
        ../calendar/yearview.h
    )
    target_link_libraries(
        yearviewtest
        Qt::Test
        Qt::Widgets
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME yearviewtest COMMAND yearviewtest)
    ecm_mark_as_test(yearviewtest)

    add_executable(
        dayviewtest
        dayviewtest.cpp
        ../calendar/dayview.cpp
        ../calendar/dayview.h
        ../calendar/eventtiming.cpp
        ../calendar/eventtiming.h
    )
    target_link_libraries(
        dayviewtest
        Qt::Test
        Qt::Widgets
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME dayviewtest COMMAND dayviewtest)
    ecm_mark_as_test(dayviewtest)

    add_executable(
        recurrenceedittest
        recurrenceedittest.cpp
        ../calendar/recurrenceedit.cpp
        ../calendar/recurrenceedit.h
    )
    target_link_libraries(
        recurrenceedittest
        Qt::Test
        KF6::CalendarCore
    )
    add_test(NAME recurrenceedittest COMMAND recurrenceedittest)
    ecm_mark_as_test(recurrenceedittest)

    add_executable(
        eventtimingtest
        eventtimingtest.cpp
        ../calendar/eventtiming.cpp
        ../calendar/eventtiming.h
        ../calendar/recurrenceedit.cpp
        ../calendar/recurrenceedit.h
    )
    target_link_libraries(
        eventtimingtest
        Qt::Test
        KF6::CalendarCore
    )
    add_test(NAME eventtimingtest COMMAND eventtimingtest)
    ecm_mark_as_test(eventtimingtest)

    add_executable(
        eventrightstest
        eventrightstest.cpp
        ../calendar/eventrights.h
    )
    target_link_libraries(
        eventrightstest
        Qt::Test
        KF6::I18n
        KPim6::AkonadiCore
    )
    add_test(NAME eventrightstest COMMAND eventrightstest)
    ecm_mark_as_test(eventrightstest)

    add_executable(
        meetinglinkstest
        meetinglinkstest.cpp
        ../calendar/meetinglinks.cpp
        ../calendar/meetinglinks.h
    )
    target_link_libraries(
        meetinglinkstest
        Qt::Test
        Qt::Core
    )
    add_test(NAME meetinglinkstest COMMAND meetinglinkstest)
    ecm_mark_as_test(meetinglinkstest)

    add_executable(
        eventreminderstest
        eventreminderstest.cpp
        ../calendar/eventreminders.cpp
        ../calendar/eventreminders.h
    )
    target_link_libraries(
        eventreminderstest
        Qt::Test
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME eventreminderstest COMMAND eventreminderstest)
    ecm_mark_as_test(eventreminderstest)

    add_executable(
        icstransfertest
        icstransfertest.cpp
        ../calendar/icstransfer.cpp
        ../calendar/icstransfer.h
    )
    target_link_libraries(
        icstransfertest
        Qt::Test
        KF6::CalendarCore
    )
    add_test(NAME icstransfertest COMMAND icstransfertest)
    ecm_mark_as_test(icstransfertest)

    add_executable(
        calendarsubscriptiontest
        calendarsubscriptiontest.cpp
        ../calendar/calendarsubscription.cpp
        ../calendar/calendarsubscription.h
        ../calendar/icstransfer.cpp
        ../calendar/icstransfer.h
        ../calendar/subscribedialog.cpp
        ../calendar/subscribedialog.h
    )
    target_link_libraries(
        calendarsubscriptiontest
        Qt::Test
        Qt::Widgets
        Qt::Network
        Qt::DBus
        KF6::I18n
        KF6::CalendarCore
        KPim6::AkonadiCore
    )
    add_test(NAME calendarsubscriptiontest COMMAND calendarsubscriptiontest)
    ecm_mark_as_test(calendarsubscriptiontest)

    add_executable(
        repeatruletest
        repeatruletest.cpp
        ../calendar/repeatrule.cpp
        ../calendar/repeatrule.h
    )
    target_link_libraries(
        repeatruletest
        Qt::Test
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME repeatruletest COMMAND repeatruletest)
    ecm_mark_as_test(repeatruletest)
endif()

if(OPUS_MC_WITH_TASKS)
    add_executable(
        taskmodeltest
        taskmodeltest.cpp
        ../calendar/eventreminders.cpp
        ../calendar/eventreminders.h
        ../tasks/taskeditdialog.cpp
        ../tasks/taskeditdialog.h
        ../tasks/taskmodel.cpp
        ../tasks/taskmodel.h
    )
    target_link_libraries(
        taskmodeltest
        Qt::Test
        Qt::Widgets
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME taskmodeltest COMMAND taskmodeltest)
    ecm_mark_as_test(taskmodeltest)

    add_executable(
        tasktablemodeltest
        tasktablemodeltest.cpp
        ../tasks/tasktablemodel.cpp
        ../tasks/tasktablemodel.h
    )
    target_link_libraries(
        tasktablemodeltest
        Qt::Test
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME tasktablemodeltest COMMAND tasktablemodeltest)
    ecm_mark_as_test(tasktablemodeltest)

    add_executable(
        taskboardtest
        taskboardtest.cpp
        ../tasks/taskboard.cpp
        ../tasks/taskboard.h
        ../tasks/tasktablemodel.cpp
        ../tasks/tasktablemodel.h
    )
    target_link_libraries(
        taskboardtest
        Qt::Test
        KF6::I18n
        KF6::CalendarCore
    )
    add_test(NAME taskboardtest COMMAND taskboardtest)
    ecm_mark_as_test(taskboardtest)

    add_executable(
        taskquickentrytest
        taskquickentrytest.cpp
        ../tasks/taskquickentry.cpp
        ../tasks/taskquickentry.h
    )
    target_link_libraries(
        taskquickentrytest
        Qt::Test
        Qt::Core
    )
    add_test(NAME taskquickentrytest COMMAND taskquickentrytest)
    ecm_mark_as_test(taskquickentrytest)
endif()

if(OPUS_MC_WITH_NOTES)
    add_executable(
        notelistmodeltest
        notelistmodeltest.cpp
        ../notes/notefilter.cpp
        ../notes/notefilter.h
        ../notes/notejournal.cpp
        ../notes/notejournal.h
        ../notes/notelinks.cpp
        ../notes/notelinks.h
        ../notes/notelistmodel.cpp
        ../notes/notelistmodel.h
        ../notes/notetags.cpp
        ../notes/notetags.h
    )
    target_link_libraries(
        notelistmodeltest
        opusmcnotecore
        Qt::Test
        Qt::Gui
        KF6::I18n
        KPim6::AkonadiCore
    )
    add_test(NAME notelistmodeltest COMMAND notelistmodeltest)
    ecm_mark_as_test(notelistmodeltest)

    add_executable(
        notefiltertest
        notefiltertest.cpp
        ../notes/notefilter.cpp
        ../notes/notefilter.h
        ../notes/notelinks.cpp
        ../notes/notelinks.h
        ../notes/notetags.cpp
        ../notes/notetags.h
    )
    target_link_libraries(
        notefiltertest
        Qt::Test
        Qt::Core
    )
    add_test(NAME notefiltertest COMMAND notefiltertest)
    ecm_mark_as_test(notefiltertest)

    add_executable(
        notepreviewtest
        notepreviewtest.cpp
        ../notes/notelinks.cpp
        ../notes/notelinks.h
        ../notes/notepreview.cpp
        ../notes/notepreview.h
    )
    target_link_libraries(
        notepreviewtest
        Qt::Test
        Qt::Widgets
    )
    add_test(NAME notepreviewtest COMMAND notepreviewtest)
    ecm_mark_as_test(notepreviewtest)

    add_executable(
        noteattachmentstest
        noteattachmentstest.cpp
        ../notes/noteattachments.cpp
        ../notes/noteattachments.h
    )
    target_link_libraries(
        noteattachmentstest
        Qt::Test
        KF6::I18n
    )
    add_test(NAME noteattachmentstest COMMAND noteattachmentstest)
    ecm_mark_as_test(noteattachmentstest)

    add_executable(
        notetagstest
        notetagstest.cpp
        ../notes/notetags.cpp
        ../notes/notetags.h
    )
    target_link_libraries(
        notetagstest
        Qt::Test
        Qt::Core
    )
    add_test(NAME notetagstest COMMAND notetagstest)
    ecm_mark_as_test(notetagstest)

    add_executable(
        notelinkstest
        notelinkstest.cpp
        ../notes/notelinks.cpp
        ../notes/notelinks.h
    )
    target_link_libraries(
        notelinkstest
        Qt::Test
        Qt::Core
    )
    add_test(NAME notelinkstest COMMAND notelinkstest)
    ecm_mark_as_test(notelinkstest)

    add_executable(
        notejournaltest
        notejournaltest.cpp
        ../notes/notejournal.cpp
        ../notes/notejournal.h
    )
    target_link_libraries(
        notejournaltest
        opusmcnotecore
        Qt::Test
        KF6::I18n
    )
    add_test(NAME notejournaltest COMMAND notejournaltest)
    ecm_mark_as_test(notejournaltest)
endif()

if(OPUS_MC_WITH_NEWS)
    foreach(_test newsarticlebrowsertest newsarticlefiltermodeltest newssubscribedialogtest)
        add_executable(
            ${_test}
            ${_test}.cpp
            ../news/newsarticlebrowser.cpp
            ../news/newsarticlebrowser.h
            ../news/newsarticlefiltermodel.cpp
            ../news/newsarticlefiltermodel.h
            ../news/newssubscribedialog.cpp
            ../news/newssubscribedialog.h
        )
        target_link_libraries(
            ${_test}
            opusmcfeedcore
            Qt::Test
            Qt::Widgets
            KF6::I18n
            KF6::WidgetsAddons
            KPim6::AkonadiCore
        )
        add_test(NAME ${_test} COMMAND ${_test})
        ecm_mark_as_test(${_test})
    endforeach()

    add_executable(
        nextcloudnewsaccountdialogtest
        nextcloudnewsaccountdialogtest.cpp
        ../news/nextcloudnewsaccountdialog.cpp
        ../news/nextcloudnewsaccountdialog.h
    )
    target_link_libraries(
        nextcloudnewsaccountdialogtest
        opusmcnextcloudnews
        Qt::Test
        Qt::Widgets
        KF6::I18n
    )
    add_test(NAME nextcloudnewsaccountdialogtest COMMAND nextcloudnewsaccountdialogtest)
    ecm_mark_as_test(nextcloudnewsaccountdialogtest)

    add_executable(
        newspinstest
        newspinstest.cpp
        ../news/newspins.cpp
        ../news/newspins.h
    )
    target_link_libraries(
        newspinstest
        Qt::Test
        KF6::ConfigCore
        KPim6::AkonadiCore
    )
    add_test(NAME newspinstest COMMAND newspinstest)
    ecm_mark_as_test(newspinstest)

    add_executable(
        newssourcestest
        newssourcestest.cpp
        ../news/newssources.cpp
        ../news/newssources.h
    )
    target_link_libraries(
        newssourcestest
        opusmcfeedcore
        Qt::Test
        Qt::Gui
        KF6::I18n
        KPim6::AkonadiCore
    )
    add_test(NAME newssourcestest COMMAND newssourcestest)
    ecm_mark_as_test(newssourcestest)

    add_executable(
        opmltest
        opmltest.cpp
        ../news/opml.cpp
        ../news/opml.h
    )
    target_link_libraries(
        opmltest
        Qt::Test
        Qt::Core
        KF6::I18n
    )
    add_test(NAME opmltest COMMAND opmltest)
    ecm_mark_as_test(opmltest)

    add_executable(
        newsnavigationtest
        newsnavigationtest.cpp
        ../news/newsnavigation.cpp
        ../news/newsnavigation.h
    )
    target_link_libraries(
        newsnavigationtest
        Qt::Test
        Qt::Gui
    )
    add_test(NAME newsnavigationtest COMMAND newsnavigationtest)
    ecm_mark_as_test(newsnavigationtest)
endif()

add_executable(
    messagelistselectiontest
    messagelistselectiontest.cpp
    ../widgets/messagelistselection.cpp
    ../widgets/messagelistselection.h
)
target_link_libraries(
    messagelistselectiontest
    Qt::Test
    Qt::Widgets
)
add_test(NAME messagelistselectiontest COMMAND messagelistselectiontest)
ecm_mark_as_test(messagelistselectiontest)

add_executable(aboutdatatest aboutdatatest.cpp)
target_compile_definitions(aboutdatatest PRIVATE NOTIFYRC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../data")
target_link_libraries(
    aboutdatatest
    Qt::Test
    KF6::ConfigCore
    KF6::CoreAddons
    KF6::I18n
    kmailprivate
)
add_test(NAME aboutdatatest COMMAND aboutdatatest)
ecm_mark_as_test(aboutdatatest)

# The message a workspace shows when its local source can't be made (#612).
add_executable(
    localsourcesfailuretest
    localsourcesfailuretest.cpp
    ../accounts/localsources.cpp
    ../accounts/localsources.h
)
target_include_directories(localsourcesfailuretest PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(
    localsourcesfailuretest
    Qt::Test
    Qt::DBus
    KF6::ConfigCore
    KF6::I18n
    KPim6::AkonadiCore
)
add_test(NAME localsourcesfailuretest COMMAND localsourcesfailuretest)
ecm_mark_as_test(localsourcesfailuretest)

add_executable(
    searchfolderkindtest
    searchfolderkindtest.cpp
    ../searchdialog/searchfolderkind.cpp
    ../searchdialog/searchfolderkind.h
    ../searchdialog/searchdescriptionattribute.cpp
    ../searchdialog/searchdescriptionattribute.h
)
target_link_libraries(
    searchfolderkindtest
    Qt::Test
    KPim6::AkonadiCore
)
add_test(NAME searchfolderkindtest COMMAND searchfolderkindtest)
ecm_mark_as_test(searchfolderkindtest)

add_executable(
    archivefoldernoticetest
    archivefoldernoticetest.cpp
    ../dialog/archivefoldernotice.cpp
    ../dialog/archivefoldernotice.h
)
target_link_libraries(
    archivefoldernoticetest
    Qt::Test
    KF6::I18n
)
add_test(NAME archivefoldernoticetest COMMAND archivefoldernoticetest)
ecm_mark_as_test(archivefoldernoticetest)

add_executable(
    configagentdelegatetest
    configagentdelegatetest.cpp
    ../configuredialog/configagentdelegate.cpp
    ../configuredialog/configagentdelegate.h
)
target_link_libraries(
    configagentdelegatetest
    Qt::Test
    Qt::Widgets
    KF6::I18n
    KF6::IconThemes
    KPim6::AkonadiCore
)
add_test(NAME configagentdelegatetest COMMAND configagentdelegatetest)
ecm_mark_as_test(configagentdelegatetest)

add_executable(pluginactionliststest pluginactionliststest.cpp)
target_compile_definitions(
    pluginactionliststest
    PRIVATE
        KMMAINWIN_RC_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../kmmainwin.rc"
)
target_link_libraries(
    pluginactionliststest
    Qt::Test
    Qt::Widgets
    KF6::XmlGui
    KPim6::PimCommonAkonadi
)
add_test(NAME pluginactionliststest COMMAND pluginactionliststest)
ecm_mark_as_test(pluginactionliststest)

# Opt-in offline scenario checks against local test servers.
add_subdirectory(offlinescenario)
add_subdirectory(googleaccount)
add_subdirectory(localsources)
