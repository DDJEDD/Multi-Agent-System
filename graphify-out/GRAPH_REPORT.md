# Graph Report - MCP-Agent  (2026-12-19)

## Corpus Check
- 52 files · ~62,150 words
- Verdict: corpus is large enough that graph structure adds value.

## Summary
- 1750 nodes · 4188 edges · 77 communities (75 shown, 2 thin omitted)
- Extraction: 92% EXTRACTED · 8% INFERRED · 0% AMBIGUOUS · INFERRED: 353 edges (avg confidence: 0.85)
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
- workflowcanvas.h
- QString
- ffmpeg_plugin.py
- .importPath
- TgBot
- TimelineView
- TelegramAccountClient
- MediaStudio::Impl
- size
- workflowcanvas.cpp
- TypeSpec
- SkillManager
- CallLog
- WorkflowPalette
- FlowLayout
- mediastudio.cpp
- QWidget
- Clip
- TokenStats
- aimanager.cpp
- InworldPortalClient
- SubagentCard
- update
- ChatBubble
- liquidglass.h
- Grade
- agents.h
- QString
- qreal
- GlassSegmentedControl
- ThemePalette
- mainwindow.h
- MaskTable
- aiprovider.cpp
- QPaintEvent
- DelayedMessage
- ProviderConfig
- TdJsonApi
- AiManager
- NetworkBackdrop
- Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia)
- QTimer
- telegramaccountclient.cpp
- CodeBlockWidget
- AiRequest
- Доступные функции и структура аргументов
- AiResult
- parse
- MCP_Agent
- send
- dropEvent
- Инструкция по использованию плагина Google Flow (generateImage, generateVideo)
- PaletteChip
- renderMessage
- buildChatArea
- PendingRequest
- AudioBed
- mediastudio.h
- ThemeFamily
- Preset
- AiError
- manifest.json
- Функция: `ReqTTSAudio`
- config.cpp
- entries
- soul.md

## God Nodes (most connected - your core abstractions)
1. `MainWindow` - 194 edges
2. `MediaStudio::Impl` - 151 edges
3. `FunnelCanvas` - 82 edges
4. `agents` - 77 edges
5. `TelegramAccountClient` - 75 edges
6. `QWidget` - 51 edges
7. `SubagentCard` - 48 edges
8. `size` - 41 edges
9. `WorkflowCanvas` - 41 edges
10. `TimelineView` - 38 edges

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
Nodes (114): AgentStatus, QStringList, agents, qint64, QList, QMap, QSet, QStringList (+106 more)

### Community 2 - "gflow_plugin.py"
Cohesion: 0.06
Nodes (49): add_opt(), as_bool(), as_int(), bad_arg(), classify(), clean_tail(), cleanup(), clip() (+41 more)

### Community 3 - "mainwindow.cpp"
Cohesion: 0.08
Nodes (45): AnimatedBackdrop::paintAurora(), AnimatedBackdrop::paintBlobs(), AnimatedBackdrop::paintContent(), AnimatedBackdrop::paintParticles(), AnimatedBackdrop::paintStarfall(), AnimatedIconButton::enterEvent(), leaveEvent, setSpin (+37 more)

### Community 4 - "FunnelCanvas"
Cohesion: 0.05
Nodes (43): Drag, function, QShowEvent, FunnelCanvas, contentEdited, m_agents, m_autoFit, m_drag (+35 more)

### Community 5 - "workflowcanvas.h"
Cohesion: 0.06
Nodes (35): QPair, Funnel, edges, id, mode, name, nodes, dragLeaveEvent (+27 more)

### Community 6 - "QString"
Cohesion: 0.13
Nodes (44): AgentSettingsResult, text, buildMinInfo(), agents, QString, extractRoleFromMinInfo(), iconButtonStyle(), addSubagent (+36 more)

### Community 7 - "ffmpeg_plugin.py"
Cohesion: 0.11
Nodes (36): as_bool(), as_int(), as_num(), ass_color(), ass_text(), ass_time(), build_ass(), check_file() (+28 more)

### Community 8 - ".importPath"
Cohesion: 0.19
Nodes (6): Kind, isMediaPath(), kindFromPath(), kindName(), mediaRoot(), MediaStudio

### Community 9 - "TgBot"
Cohesion: 0.10
Nodes (40): function, QByteArray, QJsonObject, QMap, QObject, QString, decodeChunkedBody(), Requests (+32 more)

### Community 10 - "TimelineView"
Cohesion: 0.06
Nodes (38): function, QHash, QMouseEvent, QPointF, QRectF, PreviewStage, compare, cropDraft (+30 more)

### Community 11 - "TelegramAccountClient"
Cohesion: 0.05
Nodes (36): Q_OBJECT, QHash, qint32, QJsonObject, QObject, QString, TelegramAccountClient, authorizationError (+28 more)

### Community 12 - "MediaStudio::Impl"
Cohesion: 0.04
Nodes (54): QElapsedTimer, MediaStudio::Impl, audio, bedOutputs, bedPlayers, cachedKey, cachedSource, compare (+46 more)

### Community 13 - "size"
Cohesion: 0.22
Nodes (6): size, buttonCss(), QPushButton, fieldCss(), name, text

### Community 14 - "workflowcanvas.cpp"
Cohesion: 0.10
Nodes (41): applyScroll(), QDragEnterEvent, fieldShell(), dragEnterEvent, dragMoveEvent, funnelsDir(), fusionStyle(), Q_OBJECT (+33 more)

### Community 15 - "TypeSpec"
Cohesion: 0.11
Nodes (18): QList, QPair, QStringList, FieldSpec, label, placeholder, setCatalog, GlassSegmentedControl::GlassSegmentedControl() (+10 more)

### Community 16 - "SkillManager"
Cohesion: 0.11
Nodes (27): main(), QObject, QString, QStringList, Q_OBJECT, QHash, QMap, QObject (+19 more)

### Community 17 - "CallLog"
Cohesion: 0.07
Nodes (26): CallLog, agentName, aiText, baselineHistoryTokensEst, CallLog::CallLog(), chatId, completionTokens, durationMs (+18 more)

### Community 18 - "WorkflowPalette"
Cohesion: 0.15
Nodes (16): MediaStudio::MediaStudio(), chipStyle(), QColor, FunnelCanvas::FunnelCanvas(), kindColor, QColor, polishChip(), surfaceColor() (+8 more)

### Community 19 - "FlowLayout"
Cohesion: 0.10
Nodes (16): Asset, duration, kind, name, path, thumb, QList, QPair (+8 more)

### Community 20 - "mediastudio.cpp"
Cohesion: 0.07
Nodes (38): Impl, applyCrop(), applyGrade(), boxBlur(), QDragEnterEvent, QDropEvent, QImage, QKeyEvent (+30 more)

### Community 21 - "QWidget"
Cohesion: 0.10
Nodes (22): AgentAvatar::AgentAvatar(), AnimatedBackdrop::AnimatedBackdrop(), AnimatedIconButton::AnimatedIconButton(), start, ClickableLabel::ClickableLabel(), QShowEvent, Surface, fadeToPage (+14 more)

### Community 22 - "Clip"
Cohesion: 0.05
Nodes (38): Clip, crop, fit, generatedAs, grade, id, inPoint, kind (+30 more)

### Community 23 - "TokenStats"
Cohesion: 0.10
Nodes (23): qint64, QObject, QString, Q_OBJECT, qint64, QObject, TokenStats, baselineHistoryTokensEst (+15 more)

### Community 24 - "aimanager.cpp"
Cohesion: 0.19
Nodes (20): Callback, AiManager::AiManager(), chainFor, parseTarget, providers, reload, request, setActive (+12 more)

### Community 25 - "InworldPortalClient"
Cohesion: 0.13
Nodes (20): agents, function, MessageSource, QByteArray, qint64, QObject, QString, QVariantMap (+12 more)

### Community 26 - "SubagentCard"
Cohesion: 0.06
Nodes (42): AgentAvatar, m_initials, m_paletteIndex, public, setAgentName, ClickableLabel, clicked, mousePressEvent (+34 more)

### Community 27 - "update"
Cohesion: 0.21
Nodes (27): update(), QPainterPath, QPointF, QRectF, QString, addNode, edgeAt, edgePath (+19 more)

### Community 28 - "ChatBubble"
Cohesion: 0.15
Nodes (15): ChatBubble, m_bubbleLayout, m_code, m_codeAdded, m_label, m_onGrow, m_onStudio, m_outer (+7 more)

### Community 29 - "liquidglass.h"
Cohesion: 0.16
Nodes (21): css(), QColor, QImage, QPainter, QPainterPath, qreal, QRectF, QString (+13 more)

### Community 30 - "Grade"
Cohesion: 0.11
Nodes (20): QByteArray, QJsonObject, Grade, blur, contrast, exposure, fade, highlights (+12 more)

### Community 31 - "agents.h"
Cohesion: 0.21
Nodes (11): QHash, QList, QObject, QString, QStringList, QByteArray, QJsonObject, QMap (+3 more)

### Community 32 - "QString"
Cohesion: 0.20
Nodes (8): start, QString, ffmpegBin(), ffprobeBin(), findBinary(), grabVideoFrame(), loadStill(), runCapture()

### Community 33 - "qreal"
Cohesion: 0.21
Nodes (10): audioBedLength(), clipIndexAt(), clipLength(), clipStartTime(), qreal, HistogramView, palette, source (+2 more)

### Community 34 - "GlassSegmentedControl"
Cohesion: 0.13
Nodes (18): qreal, GlassSegmentedControl, currentChanged, m_anim, m_index, m_knob, m_labels, m_palette (+10 more)

### Community 35 - "ThemePalette"
Cohesion: 0.11
Nodes (19): ThemePalette, accent, accent2, accentGreen, accentRed, bgCard, bgCardHover, bgInput (+11 more)

### Community 36 - "mainwindow.h"
Cohesion: 0.11
Nodes (17): QSet, GlassSegmentedControl, QElapsedTimer, MediaStudio, namespace(), QGraphicsOpacityEffect, QKeyEvent, QMouseEvent (+9 more)

### Community 37 - "MaskTable"
Cohesion: 0.15
Nodes (17): QObject, QString, QVariant, Q_OBJECT, QHash, QMap, QObject, QString (+9 more)

### Community 38 - "aiprovider.cpp"
Cohesion: 0.18
Nodes (13): AnthropicProvider, QList, QString, GeminiProvider, has(), HttpSpec, body, headers (+5 more)

### Community 39 - "QPaintEvent"
Cohesion: 0.09
Nodes (30): paintEvent, AnimatedBackdrop::paintEvent(), paintEvent, AvatarGradient, end, BaseColors, accent, accent2 (+22 more)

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
Cohesion: 0.12
Nodes (17): AiManager, isConfigured, m_active, m_agentTargets, m_fallbacks, m_ini, m_providers, public (+9 more)

### Community 44 - "NetworkBackdrop"
Cohesion: 0.07
Nodes (27): AnimatedIconButton, m_anim, m_baseColor, m_glyph, m_hoverColor, m_spin, Q_PROPERTY, QPushButton (+19 more)

### Community 45 - "Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia)"
Cohesion: 0.14
Nodes (13): Инструкция по использованию плагина ffmpeg (renderVideo, editPhoto, probeMedia), Ответ, Ответ, Ответ плагина, Параметры, Параметры, Параметры, Поля project (+5 more)

### Community 46 - "QTimer"
Cohesion: 0.29
Nodes (14): QTimer, clientNotCreatedMessage(), qint32, QString, processResponse, requestCodeFromUser, requestPasswordFromUser, sessionDirectory (+6 more)

### Community 47 - "telegramaccountclient.cpp"
Cohesion: 0.24
Nodes (19): qint64, QJsonObject, QJsonValue, ensureReady, handleTrackedResponse, isReady, messagePreview, normalizeProfile (+11 more)

### Community 48 - "CodeBlockWidget"
Cohesion: 0.18
Nodes (10): CodeBlockWidget, m_anim, m_body, m_chevron, m_container, m_expanded, m_expandedHeight, m_header (+2 more)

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
Cohesion: 0.47
Nodes (6): send, logout, processAuthorizationState, sendDatabaseEncryptionKey, sendPhoneNumber, sendTdlibParameters

### Community 55 - "dropEvent"
Cohesion: 0.20
Nodes (13): QDropEvent, QHash, QJsonObject, QKeyEvent, dragPos(), key, dropEvent, keyPressEvent (+5 more)

### Community 56 - "Инструкция по использованию плагина Google Flow (generateImage, generateVideo)"
Cohesion: 0.22
Nodes (8): Инструкция по использованию плагина Google Flow (generateImage, generateVideo), Ответ плагина, Параметры вызова:, Параметры вызова:, Пример вызова функции:, Пример вызова функции:, Функция: `generateImage`, Функция: `generateVideo`

### Community 57 - "PaletteChip"
Cohesion: 0.20
Nodes (12): QMouseEvent, eventPos, eventPos, PaletteChip, m_kind, m_palette, m_preset, m_press (+4 more)

### Community 58 - "renderMessage"
Cohesion: 0.25
Nodes (8): ChatEntry, code, isUser, text, time, redrawActiveHistory, renderMessage, scrollChatToBottom

### Community 59 - "buildChatArea"
Cohesion: 0.17
Nodes (10): qint64, QObject, QPushButton, attachChatFiles, buildChatArea, eventFilter, handleSendClicked, refreshAttachRow (+2 more)

### Community 60 - "PendingRequest"
Cohesion: 0.25
Nodes (8): qint64, PendingRequest, attempt, chatId, fromMessageId, kind, limit, RequestKind

### Community 61 - "AudioBed"
Cohesion: 0.18
Nodes (11): AudioBed, fadeIn, fadeOut, id, inPoint, muted, name, outPoint (+3 more)

### Community 62 - "mediastudio.h"
Cohesion: 0.50
Nodes (3): QDragEnterEvent, QDropEvent, QKeyEvent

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
- **646 isolated node(s):** `plugin_name`, `version`, `description`, `functions`, `messages` (+641 more)
  These have ≤1 connection - possible missing edges or undocumented components.
- **2 thin communities (<3 nodes) omitted from report** — run `graphify query` to explore isolated nodes.

## Suggested Questions
_Questions this graph is uniquely positioned to answer:_

- **Why does `MainWindow` connect `MainWindow` to `mainwindow.cpp`, `mainwindow.h`, `renderMessage`, `QString`, `QPaintEvent`, `workflowcanvas.h`, `TelegramAccountClient`, `NetworkBackdrop`, `QTimer`, `CodeBlockWidget`, `QWidget`, `SubagentCard`, `buildChatArea`, `ChatBubble`?**
  _High betweenness centrality (0.129) - this node is a cross-community bridge._
- **Why does `MediaStudio::Impl` connect `MediaStudio::Impl` to `QString`, `qreal`, `workflowcanvas.h`, `.importPath`, `TimelineView`, `size`, `QTimer`, `WorkflowPalette`, `FlowLayout`, `mediastudio.cpp`, `QWidget`, `Clip`, `SubagentCard`, `Grade`?**
  _High betweenness centrality (0.118) - this node is a cross-community bridge._
- **Why does `agents` connect `agents` to `mainwindow.h`, `MaskTable`, `workflowcanvas.h`, `TelegramAccountClient`, `SkillManager`, `agents.h`?**
  _High betweenness centrality (0.092) - this node is a cross-community bridge._
- **What connects `plugin_name`, `version`, `description` to the rest of the system?**
  _646 weakly-connected nodes found - possible documentation gaps or missing edges._
- **Should `agents` be split into smaller, more focused modules?**
  _Cohesion score 0.052623261694058156 - nodes in this community are weakly interconnected._
- **Should `MainWindow` be split into smaller, more focused modules?**
  _Cohesion score 0.019096413600372612 - nodes in this community are weakly interconnected._
- **Should `gflow_plugin.py` be split into smaller, more focused modules?**
  _Cohesion score 0.06078316773816481 - nodes in this community are weakly interconnected._