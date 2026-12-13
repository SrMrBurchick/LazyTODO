# LazyTODO TUI architecture

This document describes the current C++/FTXUI UI in `TUI/`: its component tree, dependencies, events, focus, controls, and use of ViewModels. Core is referenced only at the interfaces consumed by the TUI. Its internal architecture is outside this document's scope.

## Build and dependencies

From the repository root:

```sh
cmake -S TUI -B TUI/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build TUI/debug -j 4
./TUI/debug/lazytodo
```

Run without arguments to select the interactive TUI. Supplying arguments selects the CLI implemented in the same executable; CLI commands are outside this UI guide. The process working directory matters for relative configuration and log paths.

[CMakeLists.txt](CMakeLists.txt) is the source of truth for dependencies and build targets:

| Dependency | Configuration | TUI responsibility |
| --- | --- | --- |
| CMake | Minimum 3.20 | Builds the executable, fetches libraries, and generates embedded SQL |
| C++ toolchain | C++23, including library support for `std::expected` and `std::format` | Application and UI implementation |
| FTXUI | `v7.0.3`, fetched from Git | Terminal event loop, components, focus, DOM layout, and rendering |
| nlohmann/json | `v3.12.0`, fetched from Git | JSON configuration adapter |
| SQLite | Amalgamation archive `sqlite-amalgamation-3540100.zip`; built as `SQLite::SQLite3` | Local database adapter |
| `LazyTODO::Core` | Sibling `../Core` CMake subdirectory | Application/context interfaces, ViewModels, and shared types |

Initial configuration requires network access to fetch dependencies unless they are already available to CMake. Git is needed for the Git-based downloads. Use a UTF-8 terminal and a font supporting the UI's status and border symbols.

The optional graphical directory-picker helper is POSIX/Linux-oriented (`pipe2`, `posix_spawnp`, `waitpid`). It optionally tries `zenity`, `kdialog`, and `yad` in a graphical session. These programs are not required for ordinary terminal text entry. The helper's current invocation gap is described below.

Application files use the TUI `ApplicationPaths` utility: XDG directories on Linux and LocalAppData on Windows. Configuration is `config.json`, databases default to the application data directory, and logs go to the application logs directory. See [installation and migration instructions](../README.md). Windows retains manual path entry without requiring a graphical directory picker.

The optional standalone list demo is excluded from the default build:

```sh
cmake --build TUI/debug --target LazyTODOListViewDemo
./TUI/debug/LazyTODOListViewDemo
```

The current CMake file does not register a test target or CTest suite. Local files under `Tests/`, if present, are not automatically built.

## Source map

Public interfaces are under `Source/Public/TUI/`; implementations mirror them under `Source/Private/TUI/`.

| Location | Responsibility |
| --- | --- |
| [main.cpp](Source/Private/TUI/main.cpp), [App/Application.cpp](Source/Private/TUI/App/Application.cpp) | Entry point, platform initialization, interface selection, and context lifetime |
| [App/UserInterfaces/TUIUserInterface.cpp](Source/Private/TUI/App/UserInterfaces/TUIUserInterface.cpp) | Interactive UI composition, screen switching, application callbacks, and global shortcuts |
| [UI/Screens/Workspace/](Source/Private/TUI/UI/Screens/Workspace/) | Workspace, its three Spaces, and top/bottom panels |
| [UI/Views/WorkspaceListView.cpp](Source/Private/TUI/UI/Views/WorkspaceListView.cpp) | ViewModel-backed hierarchical browsing and navigation context |
| [UI/Components/ListView.h](Source/Public/TUI/UI/Components/ListView.h), [ListView.inl](Source/Public/TUI/UI/Components/ListView.inl) | Generic list selection, activation, rendering, and scrolling |
| [UI/Components/Controls/](Source/Private/TUI/UI/Components/Controls/) | Shared text input, ComboBox, and button implementations |
| [UI/PopUps/](Source/Private/TUI/UI/PopUps/) | Modal host, entity dialogs, and connection flow |
| [UI/Notifications/](Source/Private/TUI/UI/Notifications/) | Notification state and nonmodal overlay rendering |
| [UI/Style/Theme.h](Source/Public/TUI/UI/Style/Theme.h) | Shared colors, semantic status colors, and styling helpers |
| [Database/SQLiteDatabase.cpp](Source/Private/TUI/Database/SQLiteDatabase.cpp) | TUI-project implementation of the database interface |
| [Serrialization/JSONSerrializer.cpp](Source/Private/TUI/Serrialization/JSONSerrializer.cpp) | Configuration serialization; directory/class spelling follows the source |
| [Source/SQL/](Source/SQL/), [cmake/SQL.cmake](cmake/SQL.cmake) | SQL sources and generation of `generated/SQLQueries.hpp` in the build directory |
| [UI/Platform/FileDialog/](Source/Private/TUI/UI/Platform/FileDialog/) | Optional native directory-picker integration |

## Startup and component ownership

`main()` constructs `CTUIApplication`, initializes it, and calls `Run()`.

`CTUIApplication` registers `CSQLiteDatabase`, installs `CJSONSerrializer`, and selects the interactive or CLI interface. If a last-active connection exists, it attempts to connect before running the interface. It creates and binds a `CWorkspaceViewModel`, then passes references to the application and that ViewModel through [SApplicationContext](Source/Public/TUI/App/ApplicationTypes.h).

`CTUIUserInterface::Run()` creates `ftxui::App::Fullscreen()`, builds the component tree, installs callbacks, and enters `Screen.Loop()`. Main Menu is initially selected. Opening or continuing a connection loads the workspace through the application interface, refreshes the Workspace screen, and switches the active screen.

```text
CTextInputView::WithInputModes                  exclusive INSERT routing
└── CatchEvent                                 global shortcut handling
    └── CNotificationView::Wrap                 notification paint overlay
        └── CComboBoxView::WithOverlays         dropdown paint pass
            └── CPopUp                         modal focus and event boundary
                ├── Container::Tab             background screen selector
                │   ├── CMainMenuView
                │   └── CWorkspaceScreen
                │       ├── CHomeSpace
                │       ├── CContentSpace
                │       └── CInspectorSpace
                └── active popup content       present only while a dialog is open
```

FTXUI components are held through shared component handles. Views that wrap controls expose `GetComponent()`. Layout elements are recreated by rendering methods; they are not the component ownership or event tree. For example, Workspace top/bottom panels render elements but are not separate focusable Spaces.

## Workspace and hierarchy

[CWorkspaceScreen](Source/Private/TUI/UI/Screens/Workspace/WorkspaceScreen.cpp) owns the active Space and composes three columns. Current widths are derived from terminal width: Home gets `width / 7`, Inspector gets `width / 3`, and Content gets the remainder. The top and bottom panels sit outside these columns.

| Space/panel | Role |
| --- | --- |
| Home | Selects Home, Projects, or StandaloneTasks; notifies Workspace through `OnSelectionChanged` |
| Content | Wraps `CWorkspaceListView`; forwards navigation/selection changes to Workspace |
| Inspector | Shows the selected entity's properties, contextual relationship choices, Description, and Project Overview |
| Top panel | Reads bound workspace name, database type, and synchronization text; uses local fallback values when unbound |
| Bottom panel | Shows navigation hints and the current shared NORMAL/INSERT mode |

`ISpace` supplies the standard border/header rendering. Inspector has its own rendering override for the entity-type header and property layout. Colors remain sourced from `TUITheme`.

`CContentSpace::OnEvent()` invokes its selection callback after any handled child event, including navigation and activation. It is not a database subscription.

`CWorkspaceListView` adapts the ViewModel collections to generic list rows:

- Home shows Projects and standalone Tasks; Projects and StandaloneTasks roots filter those collections.
- Activating a Project opens its Tasks.
- Activating a Task with non-null SubTasks opens those SubTasks.
- Other activations can be forwarded through `OnActivated` if a caller installs that callback.
- `CurrentTarget` and `NavigationStack` track the browsing scope. Back navigation restores the previous target.

`SWorkspaceListEntry` stores a variant of weak Project/Task/SubTask ViewModel references. `SWorkspaceNavigationContext` describes the current root, Project, and parent Task; `SWorkspaceEntityContext` combines that context with the selected entity. These are TUI context types, not database requests.

Workspace's `UpdateInspector()` reads the selected row and scope, updates the path, and creates the relationship-option snapshot passed to Inspector. Inspector appends the selected Project title to its breadcrumb; Task/SubTask breadcrumbs show their supplied containing scope.

## Events and keyboard routing

Events are `ftxui::Event` values. Semantic actions use direct `std::function` callbacks. There is no TUI Request/Response queue, worker dispatch layer, or event bus in this implementation.

Routing order matters:

1. `WithInputModes` validates the active editor. In INSERT it sends every keyboard event directly to that input, except Escape, and consumes the event even when the native input returns `false`.
2. In NORMAL, the outer application `CatchEvent` handles global actions. While a popup is open it yields to the modal host. The existing Workspace Inspector dispatch check also lets Inspector consume `q`/Escape before the outer handler.
3. Notification and dropdown wrappers supply paint layers; they do not introduce another application input mode.
4. `CPopUp` sends events to the modal content, or to the selected background screen when no dialog is open.
5. Workspace routes events to its active Space and handles Space switching/application-action callbacks. Space controls handle their local navigation.

Returning `true` means an event was consumed. A child returning `false` can allow a parent to handle it; INSERT routing deliberately stops that propagation.

### Current shortcuts

These are NORMAL-mode bindings; a focused/open control may consume an event first.

| Context | Keys | Action |
| --- | --- | --- |
| Main Menu / Home / lists | `j` / `k`, Down / Up | Move selection; generic lists wrap at the ends |
| Main Menu | Enter | Invoke the selected menu action |
| Content | Enter / `l` | Activate/open the selected item |
| Content | `h` / Backspace | Navigate back in the hierarchy |
| Workspace | Tab / Shift+Tab | Switch to the next/previous Space |
| Workspace | Right / Left | Switch Spaces when Inspector/control handling has not consumed the key |
| Workspace | `n` | Open creation with the current navigation context |
| Workspace | Ctrl+N | Open creation with the general type selection |
| Workspace | `p` | Start the connection flow |
| Content Space | `d` | Request the selected entity's delete confirmation |
| Application, outside a modal | `q` | Open exit confirmation |
| Workspace, outside a modal | Escape | Return to Main Menu if not consumed by Inspector |
| Popup in NORMAL | Escape | Close if its content has not consumed the event |
| Focused text input in NORMAL | Enter | Enter INSERT; activation Enter is consumed |
| Active text input in INSERT | Escape | Return to NORMAL, preserving text and focus |

Inspector uses its existing FTXUI vertical container for property focus. Title Up/Down events are translated to previous/next control traversal. Tab at the Workspace level switches Spaces, so do not assume it traverses Inspector properties. Inside popup control containers, traversal follows that container's FTXUI configuration.

In INSERT, character input, Enter, Tab, arrows, deletion keys, Home/End, Ctrl combinations, and otherwise-unhandled keyboard events stay with the active text input. They cannot trigger Workspace switching, creation, quitting, or popup closure. Enter inserts a newline only when that input is configured multiline.

## Text input modes and rendering

[CTextInputView](Source/Private/TUI/UI/Components/Controls/TextInputView.cpp) wraps native FTXUI `Input`. The single source of mode state is its weak active-control reference. `GetInputMode()` validates that reference against focus, component validity, and membership in the registered root. The bottom panel reads this getter rather than maintaining a second mode value.

The root wrapper also detects controls no longer rendered. Destruction, detachment, hiding, or focus loss restores NORMAL. Escape clears the active reference without reverting the buffer or moving focus. Focus alone does not enter INSERT.

The input owns its buffer and byte cursor; native FTXUI handles text mutation. Rendering hides the editing cursor in NORMAL without removing focus styling. The multiline display uses FTXUI wrapping and a cursor-following `yframe`; wrapped glyph geometry supplies visual-row Up/Down navigation and click positioning.

[STextInputViewParams](Source/Public/TUI/UI/Components/Controls/TextInputView.h) exposes optional presentation settings:

| Option | Default | Meaning |
| --- | --- | --- |
| `bPassword` | `false` | Mask entered text |
| `LabelWidth` | `10` | Label-column width in the ordinary/compact row presentations |
| `bCompact` | `false` | Borderless compact presentation instead of the default bordered field |
| `bMultiline` | `false` | Enable native newline editing |
| `bExpandOnInsert` | `false` | Multiline preview in NORMAL, remaining-space editor while this control is in INSERT |
| `PreviewMaxLines` | `4` | Maximum preview text rows after wrapping; overflow indicator is separate |
| `bContentBorder` | `false` | Border around adaptive multiline content, leaving the label outside |

Inspector enables compact/adaptive multiline rendering and the content border for Description. Preview shows the start of the text, honors explicit newlines, and counts hidden visual rows after wrapping. Short text uses only its required height. INSERT expands within the parent's allocation; a scrollbar appears only on overflow. Its content border is cold in NORMAL and amber in INSERT.

The existing Inspector body layout reserves the other property/Overview rows, shrinks the Description viewport when needed, and retains whole-Inspector scrolling as a fallback. Expanding text does not change Workspace column sizes.

`SetValue()` and `Clear()` are programmatic buffer changes; when the value changes they invoke `OnChanged`. The current native `on_enter` callback is empty: `OnSubmitted` remains in the public parameter struct but is not dispatched by Enter. Single-line Enter therefore does not submit a form or end INSERT.

## Other reusable controls

[CComboBoxView](Source/Private/TUI/UI/Components/Controls/ComboBoxView.cpp) wraps FTXUI `Dropdown` and `Radiobox`. It owns item labels, the selected index, enabled state, and open state. Empty collections normalize selection to `-1`; other indices are clamped.

- `SetItems()` rebuilds the dropdown, closes it, and can invoke `OnSelectionChanged` if the index changes.
- `SetSelectedIndex()` also rebuilds/notifies when its normalized index changes.
- The default field is bordered; `bCompact` opts into a single-row label/value/indicator presentation.
- `MaxVisibleItems` defaults to six. Dropdown height is bounded by that limit and available space above/below the header; scrolling stays inside the option list.
- `WithOverlays()` paints open options after sibling controls, without contributing their height to normal layout. It must remain installed above screens and popup content.

[CButtonView](Source/Private/TUI/UI/Components/Controls/ButtonView.cpp) wraps FTXUI `Button`, applies theme styling, and gates `OnPressed` on its enabled state. ComboBoxes and buttons do not enter text INSERT mode.

## ViewModels: the TUI contract

The TUI consumes [CWorkspaceViewModel](../Core/Source/Public/Core/UI/ViewModel/Domain/WorkspaceViewModel.h) and [CEntityViewModel](../Core/Source/Public/Core/UI/ViewModel/Domain/EntityViewModel.h), including the Project/Task/SubTask specializations. They are supplied by the application context; the controls do not construct a second set of workspace models.

| UI consumer | Reads | Writes / subscription |
| --- | --- | --- |
| Workspace list | `Projects`, `StandaloneTasks`, Project `Tasks`, Task `SubTasks`, entity title/state | Installs the single `Workspace->OnContentChanged` callback to rebuild rows |
| Inspector | Entity `Title`, `Description`, `State`, type, and source validity | Calls property `SetData()` from text/state callbacks |
| Top panel | Workspace `Name`, `DatabaseType`, `SynchronizationState` | Read-only binding |
| Creation/delete preparation | Selected model/source IDs, labels, parent context, child counts | Builds dialog data; confirmed actions call the application interface |

Inspector keeps a weak selected-model reference. `Refresh()` copies model values into controls under `bRefreshing`; this suppresses writeback from programmatic `SetValue()`/ComboBox notifications. User edits attempt property writes immediately. Escape ends INSERT, not an edit transaction; there is no Inspector Save/Cancel or rollback layer.

Relationship options are snapshots of IDs/names assembled by Workspace. Project selection currently filters Parent Task options. Inspector's Project/Parent Task selectors expose getters for their selected IDs, but are not wired to entity movement or relationship persistence.

### Refresh and lifetime details

`CWorkspaceListView` borrows its workspace pointer; that source must outlive the binding. `UnbindFromSource()` clears `OnContentChanged`, the source pointer, and navigation/list state. The delegate is a single callback slot, not a multicast subscription; adding another consumer by assignment would replace the current subscriber.

Entity rows/navigation targets use weak handles. A borrowed `GetSelectedItem()` pointer is valid only until rows are rebuilt. Copy the entry/context before callbacks that can replace the list. Lock model handles and check `HasSource()` before using them.

`OnContentChanged` refreshes Content rows. It is not a universal reactive refresh of every screen. `TListView::SetItems()` emits `OnSelectionChanged` only when the selected index changes; replacing an entity at the same index does not itself emit that callback. Workspace explicitly refreshes Inspector through its selection callbacks and `Refresh()` path.

Rendering reads model-backed values for list labels. Inspector text is a local input buffer synchronized by `Refresh()`, so it can differ from the model between refreshes. `TopPanel::SetPath()` sets a fallback: when bound, its displayed path/name comes from `WorkspaceViewModel::Name` instead.

**Current writeback limitation:** the checked-in [TViewModelProperty::SetData](../Core/Source/Public/Core/UI/ViewModel/Base/ViewModelProperty.h) calls a bound setter with stored `Data` instead of the incoming argument. Inspector invokes the API as described, but that implementation can prevent the edited value from reaching the model. Do not infer successful model updates or persistence solely from the visible input buffer. This is an integration constraint, not a TUI-managed workaround.

## Semantic callbacks and application actions

```mermaid
sequenceDiagram
    participant H as Home / Content
    participant W as Workspace
    participant I as Inspector
    participant V as ViewModel property API
    H->>W: OnSelectionChanged
    W->>I: SetItem(entry, path, relationship options)
    I->>V: GetData() during Refresh()
    Note over I,V: Later, a user changes an input
    I->>V: SetData(value) through the existing callback
```

| Callback | Source → consumer | Effect |
| --- | --- | --- |
| `OnAction` | Main Menu → `CTUIUserInterface` | Continue, open a configured connection, start connection creation, or log Import |
| `OnSelectionChanged` | Home → Workspace | Change Content root and update Inspector |
| `OnSelectionChanged` | Content → Workspace | Update Inspector/path/context |
| `OnContentChanged` | Workspace ViewModel → workspace list | Rebuild visible rows |
| `OnNewConnectionRequested` | Workspace → UI interface | Start connection flow |
| `OnCreateEntityRequested` / `OnContextCreateEntityRequested` | Workspace → UI interface | Open general/contextual creation dialog |
| `OnDeleteRequested` | Workspace → UI interface | Build confirmation data for the selected entity |
| `OnChanged` / `OnSelectionChanged` | Text input / ComboBox → owner | Update a buffer binding, attempt a property write, or filter dependent choices |
| `OnConfirmed` | Dialog/flow → UI interface | Call the application interface and display the result |
| `OnCloseRequested` | Popup view → `CPopUp` | Detach content and finish its lifecycle |

The UI interface calls `Connect()`/`LoadActiveConnectionWorkspace()` for configured connections, `AddConnection()` and then `Save()` for a confirmed new connection, `AddEntity()` for creation, and `Delete()` for deletion. Results become notifications. Database operations and saving policy belong behind those calls; text controls neither execute SQL nor save on Escape.

The create dialog validates its local fields and temporarily owns the constructed entity. Its `OnConfirmed(CEntity*)` callback receives a borrowed pointer for the synchronous call; it must not be treated as a retained UI-owned object afterward.

## Popups, dropdowns, and notifications

[CPopUp](Source/Private/TUI/UI/PopUps/Base/PopUp.cpp) hosts one [IPopUpView](Source/Public/TUI/UI/PopUps/Base/IPopUpView.h) at a time. Opening replaces the previous dialog, attaches its component, installs its close callback, and invokes `OnOpen()`. Closing detaches content, clears that callback, and invokes `OnClose()`.

The host uses the popup's preferred frame size; zero dimensions are measured when opening. It renders the background, dims it, and centers/clears under the modal frame. `ActiveChild()` selects popup content while open, preventing background focus. It retains local view/content handles while dispatching because a callback may close or replace the popup during the event. An unhandled Escape closes the current modal, but INSERT Escape is intercepted earlier.

Entity creation/deletion dialogs default focus to Cancel on opening. They maintain per-dialog confirmation guards against repeated callbacks. The delete dialog displays the selected context and cascade counts; actual deletion is delegated to the UI interface's application callback.

`CNewConnectionFlow` uses a shared `SNewConnectionDraft` across parameter → optional security → overview steps. Remote connections currently take the security step; local connections skip it. Back/Next replace the hosted popup while captured draft ownership preserves field values. Confirmation closes the host and forwards the draft to the UI interface.

`CComboBoxView::WithOverlays()` paints dropdown options over popup siblings. Notifications are painted after that layer at the bottom right. Notification rendering is nonmodal and does not steal keyboard focus. There is one current notification: a new one replaces it. Info/success last three seconds, warnings five seconds, and errors remain until replaced or hidden; expiry redraws are requested through FTXUI animation frames.

## Styling and layout changes

Use [TUITheme](Source/Public/TUI/UI/Style/Theme.h) for all view colors. It defines backgrounds, active/inactive borders, primary/secondary/muted text, selected rows, and semantic task states. `Title()`, `Muted()`, `Selected()`, and `ListRow()` are existing styling helpers.

Keep component ownership/focus trees separate from visual layout. Put state and callbacks in the owning view/control; compose terminal-cell layouts with FTXUI elements. Presentation options on shared controls are opt-in so a compact Inspector change need not restyle popup fields.

Useful entry points for changes:

| Change | Start here |
| --- | --- |
| Screen-wide action or shortcut | `CTUIUserInterface.cpp` and `WorkspaceScreen.cpp` |
| Space proportions | `CWorkspaceScreen::OnRender()` |
| Hierarchical browsing | `WorkspaceListView.cpp` |
| Generic row selection/rendering | `ListView.inl` |
| Inspector composition, Overview, relationship options | `InspectorSpace.cpp` |
| NORMAL/INSERT exclusivity or text presentation | `TextInputView.cpp`; keep root routing outside shortcut handlers |
| Dropdown sizing/paint layering | `ComboBoxView.cpp` |
| Modal lifecycle | `PopUp.cpp` / `IPopUpView.h` |
| Palette or shared visual hierarchy | `Theme.h` |

## Current gaps to keep in mind

- Import currently logs an action; it is not a completed import UI.
- Project Overview exposes `SetTargetInfo()`, but Workspace does not currently call it. Unset counts/progress remain placeholders.
- Inspector relationship selectors filter/report selections but do not mutate relationships.
- Bound property writeback has the `SetData()` limitation noted above.
- The connection UI can collect remote parameters; the bundled SQLite adapter rejects remote connections. A visible form option is not proof of backend support.
- The local connection view still supplies a directory-picker `OnSubmitted` callback, but shared text input Enter does not dispatch `OnSubmitted`. Enter should not be documented as opening that picker.
- The present CMake configuration builds the application and optional list demo, not the local headless test files. Do not assume a `LazyTODOTextInputModeTests` target exists.

These points describe current source behavior, not a proposed Core redesign or promises of future functionality.
