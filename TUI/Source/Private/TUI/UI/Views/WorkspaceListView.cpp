#include "TUI/UI/Views/WorkspaceListView.h"
#include "TUI/UI/Style/Theme.h"
#include "Core/UI/ViewModel/Domain/WorkspaceViewModel.h"
#include "ftxui/component/component.hpp"
#include <algorithm>
#include <type_traits>
#include <utility>

CWorkspaceListView::CWorkspaceListView()
	: ListView(ftxui::Make<TListView<SWorkspaceListEntry>>())
{
	ListView->SetRenderer(RenderItem);
	ListView->OnActivated = [this](const auto&) { ActivateSelection(); };
	Add(ListView);
}

void CWorkspaceListView::BindToSource(CWorkspaceViewModel* Source)
{
	UnbindFromSource();
	if (Source) {
		Workspace = Source;
		Workspace->OnContentChanged = [&](){
			Refresh();
		};
		Refresh();
	}
}

void CWorkspaceListView::UnbindFromSource()
{
	if (Workspace) {
		Workspace->OnContentChanged = {};
	}
	Workspace = nullptr;
	CurrentTarget = std::monostate{};
	NavigationStack.clear();
	ListView->SetItems({});
}

void CWorkspaceListView::SetRoot(EWorkspaceContentRoot Root)
{
	ContentRoot = Root;
	CurrentTarget = std::monostate{};
	NavigationStack.clear();
	ListView->SetItems({});
	Refresh();
}

void CWorkspaceListView::Refresh()
{
	if (!Workspace) {
		return;
	}

	std::vector<TListItem<SWorkspaceListEntry>> Items;
	auto Append = [&Items](const auto& Models) {
		for (const auto& Model : Models) {
			if (Model) {
				Items.push_back({{std::weak_ptr(Model)}});
			}
		}
	};

	if (const auto* ProjectTarget = std::get_if<std::weak_ptr<CProjectViewModel>>(&CurrentTarget)) {
		if (const auto Project = ProjectTarget->lock()) {
			Append(Project->Tasks);
			ListView->SetItems(std::move(Items));
			return;
		}
	} else if (const auto* TaskTarget = std::get_if<std::weak_ptr<CTaskViewModel>>(&CurrentTarget)) {
		if (const auto Task = TaskTarget->lock()) {
			Append(Task->SubTasks);
			ListView->SetItems(std::move(Items));
			return;
		}
	}

	if (!NavigationStack.empty()) {
		CurrentTarget = std::monostate{};
		NavigationStack.clear();
		ListView->SetItems({});
	}
	if (ContentRoot != EWorkspaceContentRoot::StandaloneTasks) {
		Append(Workspace->Projects);
	}
	if (ContentRoot != EWorkspaceContentRoot::Projects) {
		Append(Workspace->StandaloneTasks);
	}
	ListView->SetItems(std::move(Items));
}

bool CWorkspaceListView::NavigateBack()
{
	if (NavigationStack.empty()) {
		return false;
	}

	CurrentTarget = NavigationStack.back();
	NavigationStack.pop_back();
	ListView->SetItems({});
	Refresh();
	return true;
}

std::string CWorkspaceListView::GetScopePath() const
{
	std::string Path;
	auto Append = [&Path](const TWorkspaceNavigationTarget& Target) {
		std::visit([&Path](const auto& Value) {
			if constexpr (!std::is_same_v<std::decay_t<decltype(Value)>, std::monostate>) {
				if (const auto Model = Value.lock()) {
					if (!Path.empty()) {
						Path += '/';
					}
					Path += Model->Title.GetData();
				}
			}
		}, Target);
	};
	for (const auto& Target : NavigationStack) {
		Append(Target);
	}
	Append(CurrentTarget);
	return Path;
}

bool CWorkspaceListView::OnEvent(ftxui::Event Input)
{
	using ftxui::Event;

	if (!Focused()) {
		return false;
	}
	if (Input == Event::Character('h') || Input == Event::ArrowLeft || Input == Event::Backspace) {
		return NavigateBack();
	}
	if (Input == Event::Character('l')) {
		Input = Event::Return;
	}
	return ComponentBase::OnEvent(Input);
}

const SWorkspaceListEntry* CWorkspaceListView::GetSelectedItem() const
{
	const auto* Item = ListView->GetSelectedItem();
	return Item ? &Item->Data : nullptr;
}

std::optional<SWorkspaceEntityContext> CWorkspaceListView::GetSelectedEntityContext() const
{
	const auto* Selected = GetSelectedItem();
	if (!Selected) {
		return std::nullopt;
	}

	const auto Context = GetNavigationContext();
	return SWorkspaceEntityContext{Selected->ViewModel, Context.Project, Context.ParentTask};
}

SWorkspaceNavigationContext CWorkspaceListView::GetNavigationContext() const
{
	SWorkspaceNavigationContext Context{.Root = ContentRoot, .Project = {}, .ParentTask = {}};
	const auto* Project = std::get_if<std::weak_ptr<CProjectViewModel>>(&CurrentTarget);
	if (const auto* ParentTask = std::get_if<std::weak_ptr<CTaskViewModel>>(&CurrentTarget)) {
		Context.ParentTask = *ParentTask;
		if (!NavigationStack.empty()) {
			Project = std::get_if<std::weak_ptr<CProjectViewModel>>(&NavigationStack.back());
		}
	}
	if (Project) {
		Context.Project = *Project;
	}
	return Context;
}

void CWorkspaceListView::SetOnActivated(std::function<void(const SWorkspaceListEntry&)> Callback)
{
	OnActivated = std::move(Callback);
}
std::shared_ptr<CEntityViewModel> CWorkspaceListView::GetCurrentTargetViewModel() const
{
    return std::visit([](const auto& Target) -> std::shared_ptr<CEntityViewModel> {
            using T = std::decay_t<decltype(Target)>;

            if constexpr (std::is_same_v<T, std::monostate>) {
                return nullptr;
            } else {
                return Target.lock();
            }
        },
        CurrentTarget
    );
}

void CWorkspaceListView::SetCurrentTarget(TWorkspaceNavigationTarget InTarget)
{
    // Unbind previous target.
    if (auto Previous = GetCurrentTargetViewModel()) {
        Previous->OnContentChanged = nullptr;
    }

    CurrentTarget = std::move(InTarget);

    // Bind new target.
    if (auto Current = GetCurrentTargetViewModel()) {
        Current->OnContentChanged = [this]() {
            Refresh();
        };
    }
}

void CWorkspaceListView::ActivateSelection()
{
	const auto* Selected = GetSelectedItem();
	if (!Selected) {
		return;
	}

	const auto Entry = *Selected;
	TWorkspaceNavigationTarget NextTarget;
	if (const auto* Project = std::get_if<std::weak_ptr<CProjectViewModel>>(&Entry.ViewModel)) {
		if (Project->expired()) {
			Refresh();
			return;
		}
		NextTarget = *Project;
	} else if (const auto* TaskTarget = std::get_if<std::weak_ptr<CTaskViewModel>>(&Entry.ViewModel)) {
		const auto Task = TaskTarget->lock();
		if (!Task) {
			Refresh();
			return;
		}
		if (std::ranges::any_of(Task->SubTasks, [](const auto& SubTask) { return SubTask != nullptr; })) {
			NextTarget = *TaskTarget;
		}
	} else if (std::get<std::weak_ptr<CSubTaskViewModel>>(Entry.ViewModel).expired()) {
		Refresh();
		return;
	}

	if (!std::holds_alternative<std::monostate>(NextTarget)) {
		NavigationStack.push_back(CurrentTarget);
		SetCurrentTarget(NextTarget);
		ListView->SetItems({});
		Refresh();
	} else if (OnActivated) {
		OnActivated(Entry);
	}
}

ftxui::Element CWorkspaceListView::RenderItem(const TListItem<SWorkspaceListEntry>& Item, const SViewState& State)
{
	using namespace ftxui;

	auto Label = std::visit([](const auto& WeakModel) -> Element {
		const auto Model = WeakModel.lock();
		if (!Model) {
			return TUITheme::Muted(text("<unavailable>"));
		}
		using TModel = typename decltype(Model)::element_type;
		if constexpr (std::is_same_v<TModel, CProjectViewModel>) {
			return TUITheme::Title(text("[Project] " + Model->Title.GetData()));
		} else {
			const auto Type = std::is_same_v<TModel, CTaskViewModel> ? "[Task] " : "[SubTask] ";
			auto Title = text(Model->Title.GetData());
			if (!Model->HasSource()) {
				return hbox({text(Type), Title});
			}

			const char* Mark = "☐ ";
			auto MarkColor = TUITheme::TODO_MARK_FG_COLOR;
			switch (Model->State.GetData()) {
			case EEntityState::InProgress:
				Mark = "◐ ";
				MarkColor = TUITheme::IN_PROGRESS_MARK_FG_COLOR;
				break;
			case EEntityState::Completed:
				Mark = "✓ ";
				MarkColor = TUITheme::COMPLETED_MARK_FG_COLOR;
				Title = Title | color(TUITheme::COMPLETED_TEXT_FG_COLOR);
				break;
			case EEntityState::TODO:
				break;
			}
			return hbox({text(Type), text(Mark) | color(MarkColor), Title});
		}
	}, Item.Data.ViewModel);

	auto Row = hbox({text(State.bSelected ? "> " : "  "), std::move(Label)});
	return TUITheme::ListRow(std::move(Row), State.bSelected, State.bFocused);
}
