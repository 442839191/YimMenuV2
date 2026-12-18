#include "Onboarding.hpp"
#include "GUI.hpp"
#include "core/commands/Commands.hpp"
#include "core/commands/BoolCommand.hpp"
#include "game/backend/AnticheatBypass.hpp"
#include "game/pointers/Pointers.hpp"
#include <shellapi.h>

namespace YimMenu
{
	static BoolCommand _OnboardingComplete{"$onboardingcomplete", "", ""};

	void ProcessOnboarding()
	{
		if (_OnboardingComplete.GetState())
			return;

		static bool ensure_popup_open = [] {
			ImGui::OpenPopup("重要提示，请阅读！");
			GUI::SetOnboarding(true);
			return true;
		}();

		const auto window_size = ImVec2{700, 500};
		const auto window_position = ImVec2{(*Pointers.ScreenResX - window_size.x) / 2, (*Pointers.ScreenResY - window_size.y) / 2};

		ImGui::SetNextWindowSize(window_size, ImGuiCond_Once);
		ImGui::SetNextWindowPos(window_position, ImGuiCond_Once);

		if (ImGui::BeginPopupModal("重要提示，请阅读！", nullptr, ImGuiWindowFlags_NoSavedSettings))
		{
			ImGui::TextWrapped("%s",
			    "欢迎使用 YimMenuV2！按 INSERT 或 Ctrl+\\ 可打开菜单。由于引入了 BattlEye，加入并留在公开战局的能力受到了严重限制。"
			    "你可以选择仅与其他 YimMenu 用户一起游玩，也可以选择连接到受 BattlEye 保护的常规战局。"
			    "你会在三分钟内被自动踢出常规战局，并且可能被临时禁止加入"
			    "最长两天，即使重新启用 BattlEye 也是如此。");
			static int value = 0;
			ImGui::RadioButton("仅与 YimMenu 用户游玩", &value, 0);
			ImGui::SameLine();
			ImGui::RadioButton("与所有玩家游玩（不可用！）", &value, 1);
			ImGui::TextWrapped("%s",
			    "你可以随时在 网络 > 伪装 > 仅加入 YimMenu 战局 中更改此选项。我们的官方仓库位于 "
			    "https://github.com/YimMenu/YimMenuV2。请务必只从 GitHub 下载本菜单，以免遭遇恶意软件。"
			    "你可以通过该仓库报告问题、提出功能建议并提交拉取请求来参与贡献。我们还拥有一个 "
			    "Matrix 服务器，地址为 https://matrix.to/#/#yimmenu:matrix.org，便于更快速地与开发者"
			    "及其他用户交流。Matrix 是 Discord 的免费开源替代品，注册账号安全又简单");
			if (ImGui::Button("打开 GitHub"))
			{
				ShellExecuteA(NULL, "open", "https://github.com/YimMenu/YimMenuV2", NULL, NULL, SW_SHOWNORMAL);
			}
			ImGui::SameLine();
			if (ImGui::Button("打开 Matrix 服务器"))
			{
				ShellExecuteA(NULL, "open", "https://matrix.to/#/#yimmenu:matrix.org", NULL, NULL, SW_SHOWNORMAL);
			}
			ImGui::TextWrapped("%s",
			    "请定期检查更新；我们每晚都会发布新版本。最重要的是，尽情摆弄并享受 YimMenu 带来的乐趣吧！");
			if (ImGui::Button("关闭"))
			{
				Commands::GetCommand<BoolCommand>("cheaterpool"_J)->SetState(!value);
				_OnboardingComplete.SetState(true);
				GUI::SetOnboarding(false);
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
	}
}