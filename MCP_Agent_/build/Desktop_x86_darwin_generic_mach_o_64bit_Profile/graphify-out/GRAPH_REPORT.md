# Graph Report - Desktop_x86_darwin_generic_mach_o_64bit_Profile  (2026-12-19)

## Corpus Check
- 18 files · ~8,519 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 226 nodes · 292 edges · 21 communities (17 shown, 4 thin omitted)
- Extraction: 100% EXTRACTED · 0% INFERRED · 0% AMBIGUOUS
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `7df0fd32`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- moc_mainwindow.cpp
- moc_telegramaccountclient.cpp
- moc_workflowcanvas.cpp
- moc_agents.cpp
- Call
- QString
- moc_mediastudio.cpp
- moc_aimanager.cpp
- QMetaObject
- moc_mediaeditor.cpp
- moc_phonenumber.cpp
- moc_skillmanager.cpp
- moc_tgbot.cpp
- Ui_MainWindow
- Агент 1/soul.md
- Агент 1/system_prompt.md
- Главный агент/soul.md
- Главный агент/system_prompt.md

## God Nodes (most connected - your core abstractions)
1. `agents::requestSendMessagesDelayed()` - 4 edges
2. `agents::requestSendMessagesToUIDelayed()` - 4 edges
3. `TelegramAccountClient::userMessageReceived()` - 4 edges
4. `agents::qt_static_metacall()` - 3 edges
5. `agents::requestSendPhoto()` - 3 edges
6. `agents::requestSendSticker()` - 3 edges
7. `agents::requestMessageToUI()` - 3 edges
8. `AiManager::qt_static_metacall()` - 3 edges
9. `AnimatedBackdrop::qt_static_metacall()` - 3 edges
10. `NetworkBackdrop::qt_static_metacall()` - 3 edges

## Surprising Connections (you probably didn't know these)
- None detected - all connections are within the same source files.

## Import Cycles
- None detected.

## Communities (21 total, 4 thin omitted)

### Community 0 - "moc_mainwindow.cpp"
Cohesion: 0.06
Nodes (9): qt_meta_tag_ZN10MainWindowE_t, qt_meta_tag_ZN11AgentAvatarE_t, qt_meta_tag_ZN12SubagentCardE_t, qt_meta_tag_ZN12ToggleSwitchE_t, qt_meta_tag_ZN14ClickableFrameE_t, qt_meta_tag_ZN14ClickableLabelE_t, qt_meta_tag_ZN15NetworkBackdropE_t, qt_meta_tag_ZN16AnimatedBackdropE_t (+1 more)

### Community 1 - "moc_telegramaccountclient.cpp"
Cohesion: 0.11
Nodes (20): Call, qint64, QMetaObject, QObject, QString, qt_meta_tag_ZN21TelegramAccountClientE_t, TelegramAccountClient::authorizationError(), TelegramAccountClient::chatsLoaded() (+12 more)

### Community 2 - "moc_workflowcanvas.cpp"
Cohesion: 0.11
Nodes (15): Call, QMetaObject, QObject, FunnelCanvas::metaObject(), FunnelCanvas::qt_metacall(), FunnelCanvas::qt_static_metacall(), GlassSegmentedControl::metaObject(), GlassSegmentedControl::qt_metacall() (+7 more)

### Community 3 - "moc_agents.cpp"
Cohesion: 0.15
Nodes (18): DelayedMessage, agents::metaObject(), agents::qt_metacall(), agents::qt_static_metacall(), agents::requestError(), agents::requestMessageToUI(), agents::requestSendMessagesDelayed(), agents::requestSendMessagesToUIDelayed() (+10 more)

### Community 4 - "Call"
Cohesion: 0.14
Nodes (20): AgentAvatar::qt_metacall(), AgentAvatar::qt_static_metacall(), AnimatedBackdrop::qt_metacall(), AnimatedBackdrop::qt_static_metacall(), AnimatedIconButton::qt_metacall(), AnimatedIconButton::qt_static_metacall(), ClickableFrame::qt_metacall(), ClickableFrame::qt_static_metacall() (+12 more)

### Community 5 - "QString"
Cohesion: 0.13
Nodes (15): QString, MainWindow::appAiKeyChanged(), MainWindow::appAiModelChanged(), MainWindow::appTelegramTokenChanged(), MainWindow::mainAgentRenamed(), MainWindow::mainAgentRoleChanged(), MainWindow::messageSubmitted(), MainWindow::subagentRemoveRequested() (+7 more)

### Community 6 - "moc_mediastudio.cpp"
Cohesion: 0.18
Nodes (9): Call, QMetaObject, QObject, QString, MediaStudio::metaObject(), MediaStudio::qt_metacall(), MediaStudio::qt_static_metacall(), MediaStudio::statusMessage() (+1 more)

### Community 7 - "moc_aimanager.cpp"
Cohesion: 0.22
Nodes (7): AiManager::metaObject(), AiManager::qt_metacall(), AiManager::qt_static_metacall(), Call, QMetaObject, QObject, qt_meta_tag_ZN9AiManagerE_t

### Community 8 - "QMetaObject"
Cohesion: 0.20
Nodes (10): AgentAvatar::metaObject(), AnimatedBackdrop::metaObject(), AnimatedIconButton::metaObject(), ClickableFrame::metaObject(), ClickableLabel::metaObject(), QMetaObject, MainWindow::metaObject(), NetworkBackdrop::metaObject() (+2 more)

### Community 9 - "moc_mediaeditor.cpp"
Cohesion: 0.22
Nodes (7): Call, QMetaObject, QObject, MediaStudio::metaObject(), MediaStudio::qt_metacall(), MediaStudio::qt_static_metacall(), qt_meta_tag_ZN11MediaStudioE_t

### Community 10 - "moc_phonenumber.cpp"
Cohesion: 0.22
Nodes (7): Call, QMetaObject, QObject, phonenumber::metaObject(), phonenumber::qt_metacall(), phonenumber::qt_static_metacall(), qt_meta_tag_ZN11phonenumberE_t

### Community 11 - "moc_skillmanager.cpp"
Cohesion: 0.22
Nodes (7): Call, QMetaObject, QObject, qt_meta_tag_ZN12SkillManagerE_t, SkillManager::metaObject(), SkillManager::qt_metacall(), SkillManager::qt_static_metacall()

### Community 12 - "moc_tgbot.cpp"
Cohesion: 0.22
Nodes (7): Call, QMetaObject, QObject, qt_meta_tag_ZN5TgBotE_t, TgBot::metaObject(), TgBot::qt_metacall(), TgBot::qt_static_metacall()

### Community 13 - "Ui_MainWindow"
Cohesion: 0.67
Nodes (3): QT_BEGIN_NAMESPACE, MainWindow, Ui_MainWindow()

## Knowledge Gaps
- **24 isolated node(s):** `qt_meta_tag_ZN6agentsE_t`, `qt_meta_tag_ZN9AiManagerE_t`, `qt_meta_tag_ZN16AnimatedBackdropE_t`, `qt_meta_tag_ZN15NetworkBackdropE_t`, `qt_meta_tag_ZN12ToggleSwitchE_t` (+19 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **4 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **What connects `qt_meta_tag_ZN6agentsE_t`, `qt_meta_tag_ZN9AiManagerE_t`, `qt_meta_tag_ZN16AnimatedBackdropE_t` to the rest of the system?**
  _24 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `moc_mainwindow.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.06060606060606061 - nodes in this community are weakly interconnected._
- **Should `moc_telegramaccountclient.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.11 - nodes in this community are weakly interconnected._
- **Should `moc_workflowcanvas.cpp` be split into smaller, more focused modules?**
  _Cohesion score 0.11 - nodes in this community are weakly interconnected._
- **Should `Call` be split into smaller, more focused modules?**
  _Cohesion score 0.14210526315789473 - nodes in this community are weakly interconnected._
- **Should `QString` be split into smaller, more focused modules?**
  _Cohesion score 0.13333333333333333 - nodes in this community are weakly interconnected._