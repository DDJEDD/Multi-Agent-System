# Graph Report - MCP-Agent  (2026-12-19)

## Corpus Check
- 52 files · ~57,810 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 1650 nodes · 3848 edges · 77 communities (75 shown, 2 thin omitted)
- Extraction: 91% EXTRACTED · 9% INFERRED · 0% AMBIGUOUS · INFERRED: 332 edges (avg confidence: 0.85)
- Token cost: 0 input · 0 output

## Graph Freshness
- Built from commit: `7df0fd32`
- Run `git rev-parse HEAD` and compare to check if the graph is stale.
- Run `graphify update .` after code changes (no API cost).

## Community Hubs (Navigation)
- agents
- MainWindow
- gflow_plugin.py
- mainwindow.cpp
- FunnelCanvas
- WorkflowCanvas
- QString
- ffmpeg_plugin.py
- MediaStudio::Impl
- TgBot
- TimelineView
- TelegramAccountClient
- Clip
- .rebuildInspector
- workflowcanvas.cpp
- QString
- SkillManager
- CallLog
- WorkflowPalette
- QImage
- mediaeditor.cpp
- QWidget
- QString
- TokenStats
- aimanager.cpp
- InworldPortalClient
- SubagentCard
- QPointF
- QTimer
- liquidglass.h
- size
- agents.h
- QFrame
- Grade
- GlassSegmentedControl
- ThemePalette
- mainwindow.h
- MaskTable
- aiprovider.cpp
- QColor
- DelayedMessage
- ProviderConfig
- TdJsonApi
- AiManager
- NetworkBackdrop
- Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia)
- QString
- telegramaccountclient.cpp
- CodeBlockWidget
- AiRequest
- Доступные функции и структура аргументов
- AiResult
- parse
- MCP_Agent
- send
- BaseColors
- Инструкция по использованию плагина Google Flow (generateImage, generateVideo)
- AnimatedIconButton
- QString
- ToggleSwitch
- PendingRequest
- AgentAvatar
- QLabel
- ThemeFamily
- Preset
- AiError
- manifest.json
- Функция: `ReqTTSAudio`
- config.cpp
- entries
- soul.md

## God Nodes (most connected - your core abstractions)
1. `MainWindow` - 181 edges
2. `MediaStudio::Impl` - 113 edges
3. `FunnelCanvas` - 82 edges
4. `agents` - 77 edges
5. `TelegramAccountClient` - 75 edges
6. `QWidget` - 51 edges
7. `SubagentCard` - 48 edges
8. `WorkflowCanvas` - 41 edges
9. `Clip` - 34 edges
10. `WorkflowPalette` - 31 edges

## Surprising Connections (you probably didn't know these)
- `handleCoreFunction` --calls--> `ok`  [INFERRED]
  MCP_Agent_/agents.h → MCP_Agent_/aiprovider.h
- `handleCoreFunction` --calls--> `request`  [INFERRED]
  MCP_Agent_/agents.h → MCP_Agent_/aimanager.h
- `tryTarget` --calls--> `toEnvelope`  [INFERRED]
  MCP_Agent_/aimanager.h → MCP_Agent_/aiprovider.h
- `setAgentName` --calls--> `update()`  [INFERRED]
  MCP_Agent_/mainwindow.h → MCP_Agent_/liquidglass.h
- `AnimatedBackdrop::AnimatedBackdrop()` --calls--> `update()`  [INFERRED]
  MCP_Agent_/mainwindow.cpp → MCP_Agent_/liquidglass.h

## Import Cycles
- None detected.

## Communities (77 total, 2 thin omitted)

### Community 0 - "agents"
Cohesion: 0.05
Nodes (108): agents, agents::agents(), buildFilesCatalog, buildPluginsCatalog, changeAgentName, checkreq, continueChain, createAgent (+100 more)

### Community 1 - "MainWindow"
Cohesion: 0.02
Nodes (93): agents, qint64, QList, QMap, QSet, MainWindow, addSubagentButton, addSubagentRequested (+85 more)

### Community 2 - "gflow_plugin.py"
Cohesion: 0.06
Nodes (49): add_opt(), as_bool(), as_int(), bad_arg(), classify(), clean_tail(), cleanup(), clip() (+41 more)

### Community 3 - "mainwindow.cpp"
Cohesion: 0.07
Nodes (55): AgentStatus, setAgentName, AnimatedBackdrop::AnimatedBackdrop(), AnimatedBackdrop::paintAurora(), AnimatedBackdrop::paintBlobs(), AnimatedBackdrop::paintContent(), AnimatedBackdrop::paintParticles(), AnimatedBackdrop::paintStarfall() (+47 more)

### Community 4 - "FunnelCanvas"
Cohesion: 0.05
Nodes (52): Drag, update(), QPushButton, SendButton, function, QDragEnterEvent, QKeyEvent, QShowEvent (+44 more)

### Community 5 - "WorkflowCanvas"
Cohesion: 0.05
Nodes (49): QPair, Funnel, edges, id, mode, name, nodes, FunnelEdge (+41 more)

### Community 6 - "QString"
Cohesion: 0.13
Nodes (42): AgentSettingsResult, text, buildMinInfo(), agents, QString, extractRoleFromMinInfo(), loadPalette(), addSubagent (+34 more)

### Community 7 - "ffmpeg_plugin.py"
Cohesion: 0.11
Nodes (36): as_bool(), as_int(), as_num(), ass_color(), ass_text(), ass_time(), build_ass(), check_file() (+28 more)

### Community 8 - "MediaStudio::Impl"
Cohesion: 0.05
Nodes (40): QByteArray, QElapsedTimer, MediaStudio::Impl, audio, cachedKey, cachedSource, compare, compareButton (+32 more)

### Community 9 - "TgBot"
Cohesion: 0.10
Nodes (40): function, QByteArray, QJsonObject, QMap, QObject, QString, decodeChunkedBody(), Requests (+32 more)

### Community 10 - "TimelineView"
Cohesion: 0.07
Nodes (30): function, QHash, QMouseEvent, PreviewStage, compare, cropDraft, cropMode, dragging (+22 more)

### Community 11 - "TelegramAccountClient"
Cohesion: 0.05
Nodes (37): Q_OBJECT, QHash, qint32, QJsonObject, QObject, QString, TelegramAccountClient, authorizationError (+29 more)

### Community 12 - "Clip"
Cohesion: 0.06
Nodes (35): Clip, crop, fit, grade, id, inPoint, kind, muted (+27 more)

### Community 13 - ".rebuildInspector"
Cohesion: 0.20
Nodes (6): buttonCss(), QPushButton, fieldCss(), name, projectToJson(), text

### Community 14 - "workflowcanvas.cpp"
Cohesion: 0.14
Nodes (32): applyScroll(), QList, QPair, QStringList, fieldShell(), dragMoveEvent, setCatalog, wheelEvent (+24 more)

### Community 15 - "QString"
Cohesion: 0.10
Nodes (29): QDropEvent, QHash, QJsonObject, QString, dragPos(), FieldSpec, key, label (+21 more)

### Community 16 - "SkillManager"
Cohesion: 0.11
Nodes (27): main(), QObject, QString, QStringList, Q_OBJECT, QHash, QMap, QObject (+19 more)

### Community 17 - "CallLog"
Cohesion: 0.07
Nodes (26): CallLog, agentName, aiText, baselineHistoryTokensEst, CallLog::CallLog(), chatId, completionTokens, durationMs (+18 more)

### Community 18 - "WorkflowPalette"
Cohesion: 0.09
Nodes (26): AnimatedBackdrop::paintEvent(), MediaStudio::MediaStudio(), chipStyle(), QColor, FunnelCanvas::FunnelCanvas(), kindColor, QColor, PaletteChip (+18 more)

### Community 19 - "QImage"
Cohesion: 0.10
Nodes (23): applyCrop(), applyGrade(), Asset, duration, kind, name, path, thumb (+15 more)

### Community 20 - "mediaeditor.cpp"
Cohesion: 0.11
Nodes (21): Impl, QDragEnterEvent, QDropEvent, QKeyEvent, QVBoxLayout, Q_OBJECT, MediaStudio, activate (+13 more)

### Community 21 - "QWidget"
Cohesion: 0.09
Nodes (20): AgentAvatar::AgentAvatar(), AnimatedIconButton::AnimatedIconButton(), ClickableLabel::ClickableLabel(), advanceCodeTypewriter, buildChatArea, buildCodePanel, buildMainView, buildUi (+12 more)

### Community 22 - "QString"
Cohesion: 0.18
Nodes (14): Kind, QString, QStringList, ffmpegBin(), ffprobeBin(), findBinary(), grabVideoFrame(), isMediaPath() (+6 more)

### Community 23 - "TokenStats"
Cohesion: 0.10
Nodes (23): qint64, QObject, QString, Q_OBJECT, qint64, QObject, TokenStats, baselineHistoryTokensEst (+15 more)

### Community 24 - "aimanager.cpp"
Cohesion: 0.16
Nodes (23): Callback, AiManager::AiManager(), chainFor, parseTarget, providers, reload, request, setActive (+15 more)

### Community 25 - "InworldPortalClient"
Cohesion: 0.12
Nodes (22): agents, agents, function, MessageSource, QByteArray, qint64, QObject, QString (+14 more)

### Community 26 - "SubagentCard"
Cohesion: 0.08
Nodes (24): Status, QVBoxLayout, SubagentCard, clicked, enabledToggled, m_avatar, m_collapsed, m_enabled (+16 more)

### Community 27 - "QPointF"
Cohesion: 0.21
Nodes (22): QMouseEvent, QPainterPath, QPointF, QRectF, edgeAt, edgePath, eventPos, findNode (+14 more)

### Community 28 - "QTimer"
Cohesion: 0.13
Nodes (18): ChatBubble, m_bubbleLayout, m_code, m_codeAdded, m_label, m_onGrow, m_outer, m_pos (+10 more)

### Community 29 - "liquidglass.h"
Cohesion: 0.16
Nodes (21): css(), QColor, QImage, QPainter, QPainterPath, qreal, QRectF, QString (+13 more)

### Community 30 - "size"
Cohesion: 0.24
Nodes (11): size, clipIndexAt(), clipLength(), clipStartTime(), QPointF, qreal, formatTime(), projectDuration() (+3 more)

### Community 31 - "agents.h"
Cohesion: 0.27
Nodes (9): QHash, QList, QObject, QString, QStringList, QByteArray, QJsonObject, QMap (+1 more)

### Community 32 - "QFrame"
Cohesion: 0.15
Nodes (18): ClickableFrame, applyStyle, ClickableFrame::ClickableFrame(), clicked, ClickableFrame::enterEvent(), leaveEvent, m_hovered, m_selected (+10 more)

### Community 33 - "Grade"
Cohesion: 0.11
Nodes (19): QJsonObject, QList, QPair, Grade, blur, contrast, exposure, fade (+11 more)

### Community 34 - "GlassSegmentedControl"
Cohesion: 0.13
Nodes (18): qreal, GlassSegmentedControl, currentChanged, m_anim, m_index, m_knob, m_labels, m_palette (+10 more)

### Community 35 - "ThemePalette"
Cohesion: 0.11
Nodes (19): ThemePalette, accent, accent2, accentGreen, accentRed, bgCard, bgCardHover, bgInput (+11 more)

### Community 36 - "mainwindow.h"
Cohesion: 0.11
Nodes (16): QSet, GlassSegmentedControl, QElapsedTimer, MediaStudio, namespace(), QGraphicsOpacityEffect, QKeyEvent, QMouseEvent (+8 more)

### Community 37 - "MaskTable"
Cohesion: 0.15
Nodes (17): QObject, QString, QVariant, Q_OBJECT, QHash, QMap, QObject, QString (+9 more)

### Community 38 - "aiprovider.cpp"
Cohesion: 0.18
Nodes (13): AnthropicProvider, QList, QString, GeminiProvider, has(), HttpSpec, body, headers (+5 more)

### Community 39 - "QColor"
Cohesion: 0.18
Nodes (17): paintEvent, AvatarGradient, end, buildPalette(), builtinBaseColors(), QColor, lerpColor(), buildSettingsPage (+9 more)

### Community 40 - "DelayedMessage"
Cohesion: 0.12
Nodes (16): AggregatedMessages, fullAiResponse, messages, AgentCall, agentName, args, functionName, id (+8 more)

### Community 41 - "ProviderConfig"
Cohesion: 0.14
Nodes (15): AiProvider, buildRequest, create, m_cfg, parseResponse, ProviderConfig, apiKey, extraHeaders (+7 more)

### Community 42 - "TdJsonApi"
Cohesion: 0.15
Nodes (14): CreateFn, DestroyFn, ExecuteFn, QObject, TdJsonApi, create, destroy, error (+6 more)

### Community 43 - "AiManager"
Cohesion: 0.14
Nodes (14): AiManager, isConfigured, m_active, m_agentTargets, m_fallbacks, m_ini, m_providers, public (+6 more)

### Community 44 - "NetworkBackdrop"
Cohesion: 0.16
Nodes (10): qreal, Surface, NetworkBackdrop, m_enabled, m_glow, m_mode, m_phase, m_surface (+2 more)

### Community 45 - "Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia)"
Cohesion: 0.14
Nodes (13): Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia), Ответ, Ответ, Ответ плагина, Параметры, Параметры, Параметры, Поля project (+5 more)

### Community 46 - "QString"
Cohesion: 0.27
Nodes (14): clientNotCreatedMessage(), qint32, QString, processResponse, processUpdate, requestCodeFromUser, requestPasswordFromUser, sessionDirectory (+6 more)

### Community 47 - "telegramaccountclient.cpp"
Cohesion: 0.36
Nodes (13): qint64, QJsonValue, ensureReady, handleTrackedResponse, requestChats, requestMessages, requestProfile, sendHistoryRequest (+5 more)

### Community 48 - "CodeBlockWidget"
Cohesion: 0.17
Nodes (11): CodeBlockWidget, m_anim, m_body, m_chevron, m_container, m_expanded, m_expandedHeight, m_header (+3 more)

### Community 49 - "AiRequest"
Cohesion: 0.18
Nodes (12): AiMessage, imageJpeg, role, text, AiRequest, jsonMode, maxTokens, messages (+4 more)

### Community 50 - "Доступные функции и структура аргументов"
Cohesion: 0.18
Nodes (10): 1. Отправка сообщений пользователю (`messages`), 2. Управление субагентами (`createAgent`, `deleteAgent`, `changeAgentName`, `editFile`, `getFile`, `reqAgent`), 3. Инфраструктура и плагины (Динамические возможности), 4. Генерация озвучки через плагин Inworld (`ReqTTSAudio` / `reqTTS`), Доступные функции и структура аргументов, Критически важные правила формата ответа, Множественные вызовы и самовызов за один ответ, Промпт для Главного агента (Оркестратора) (+2 more)

### Community 51 - "AiResult"
Cohesion: 0.35
Nodes (8): AiResult, error, ok, text, toEnvelope, QJsonObject, emptyResponse(), emptyText()

### Community 52 - "parse"
Cohesion: 0.33
Nodes (10): QJsonObject, QList, QString, JSONParser, extractFirstJsonObject, parse, sanitizeJsonText, looksLikeCallStack() (+2 more)

### Community 53 - "MCP_Agent"
Cohesion: 0.18
Nodes (10): Agents, Architecture, Function-calling protocol, How it works, MCP_Agent, Project layout, Requirements, Roles & permissions (+2 more)

### Community 54 - "send"
Cohesion: 0.27
Nodes (10): QJsonObject, send, logout, messagePreview, normalizeProfile, processAuthorizationState, send, sendDatabaseEncryptionKey (+2 more)

### Community 55 - "BaseColors"
Cohesion: 0.22
Nodes (9): BaseColors, accent, accent2, bg, border, card, danger, panel (+1 more)

### Community 56 - "Инструкция по использованию плагина Google Flow (generateImage, generateVideo)"
Cohesion: 0.22
Nodes (8): Инструкция по использованию плагина Google Flow (generateImage, generateVideo), Ответ плагина, Параметры вызова:, Параметры вызова:, Пример вызова функции:, Пример вызова функции:, Функция: `generateImage`, Функция: `generateVideo`

### Community 57 - "AnimatedIconButton"
Cohesion: 0.25
Nodes (8): AnimatedIconButton, m_anim, m_baseColor, m_glyph, m_hoverColor, m_spin, Q_PROPERTY, QPushButton

### Community 58 - "QString"
Cohesion: 0.25
Nodes (6): ChatEntry, code, isUser, text, time, QString

### Community 59 - "ToggleSwitch"
Cohesion: 0.25
Nodes (7): QPropertyAnimation, ToggleSwitch, m_anim, m_checked, m_knobPos, Q_PROPERTY, toggled

### Community 60 - "PendingRequest"
Cohesion: 0.25
Nodes (8): qint64, PendingRequest, attempt, chatId, fromMessageId, kind, limit, RequestKind

### Community 61 - "AgentAvatar"
Cohesion: 0.29
Nodes (7): AgentAvatar, m_initials, m_paletteIndex, paintEvent, public, QWidget(), QT_END_NAMESPACE

### Community 62 - "QLabel"
Cohesion: 0.33
Nodes (6): ClickableLabel, clicked, mousePressEvent, public, Q_OBJECT, QLabel

### Community 63 - "ThemeFamily"
Cohesion: 0.29
Nodes (7): QList, themeFamilies(), ThemeFamily, darkId, id, label, lightId

### Community 64 - "Preset"
Cohesion: 0.40
Nodes (5): Preset, host, name, path, type

### Community 65 - "AiError"
Cohesion: 0.40
Nodes (5): AiError, http, kind, message, Kind

### Community 66 - "manifest.json"
Cohesion: 0.40
Nodes (4): description, functions, plugin_name, version

### Community 67 - "Функция: `ReqTTSAudio`"
Cohesion: 0.40
Nodes (4): Инструкция по использованию плагина Inworld TTS (ReqTTSAudio), Параметры вызова:, Пример вызова функции:, Функция: `ReqTTSAudio`

### Community 69 - "entries"
Cohesion: 0.67
Nodes (3): entries(), Entry, QList

## Knowledge Gaps
- **605 isolated node(s):** `plugin_name`, `version`, `description`, `functions`, `messages` (+600 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `MainWindow` connect `MainWindow` to `QFrame`, `mainwindow.cpp`, `mainwindow.h`, `SubagentCard`, `QString`, `QColor`, `WorkflowCanvas`, `TelegramAccountClient`, `NetworkBackdrop`, `CodeBlockWidget`, `QWidget`, `AnimatedIconButton`, `QString`, `ToggleSwitch`, `QTimer`, `AgentAvatar`, `QLabel`?**
  _High betweenness centrality (0.139) - this node is a cross-community bridge._
- **Why does `QTimer` connect `QTimer` to `agents`, `MainWindow`, `mainwindow.cpp`, `mainwindow.h`, `FunnelCanvas`, `QString`, `QColor`, `MediaStudio::Impl`, `TgBot`, `TelegramAccountClient`, `NetworkBackdrop`, `QString`, `telegramaccountclient.cpp`, `workflowcanvas.cpp`, `mediaeditor.cpp`, `agents.h`?**
  _High betweenness centrality (0.102) - this node is a cross-community bridge._
- **Why does `agents` connect `agents` to `mainwindow.h`, `MaskTable`, `WorkflowCanvas`, `TelegramAccountClient`, `SkillManager`, `agents.h`?**
  _High betweenness centrality (0.091) - this node is a cross-community bridge._
- **What connects `plugin_name`, `version`, `description` to the rest of the system?**
  _605 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `agents` be split into smaller, more focused modules?**
  _Cohesion score 0.052623261694058156 - nodes in this community are weakly interconnected._
- **Should `MainWindow` be split into smaller, more focused modules?**
  _Cohesion score 0.021505376344086023 - nodes in this community are weakly interconnected._
- **Should `gflow_plugin.py` be split into smaller, more focused modules?**
  _Cohesion score 0.06078316773816481 - nodes in this community are weakly interconnected._