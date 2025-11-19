// Licensed under the MIT License.

#include "script.h"
#include "common.hpp"
#include "UI/Menu.hpp"
#include "UI/UIUtil.h"
#include "Submenus/Examples.hpp"

#include "eventhandler.hpp"
#include "hookhandler.hpp"
#include "util.hpp"
#include "globals.h"
#include "console.h"

#include "..\..\inc\MinHook.h"

#include "rage.hpp"

#include "scanner.hpp"
#include "log.h"
#include <map>

/*
#########################################################################
# RDR2 Native UI Menu Base
# Made by TuffyTown (Halen84)
# Menu base that is used to make similar menus to how they are in-game
# =======================================================================
# Credits: Alexander Blade (ScriptHook SDK), GitHub Contributors
# GitHub Link: https://github.com/Halen84/RDR2-Native-Menu-Base
# License: MIT
#########################################################################
*/

/*
HELP & INFO:

- The UI will look and function the best on 1920x1080 displays
- The "Submenus" folder is where you can put your functions for options. Its up to you how you want to organize everything.
- ^^^ You can also create the options in other files as long as you call it in InitializeMenu()
- To change keybinds, see UI/Menu.cpp in CheckInput()
- UI/Options/ contains all option types
- UI/Submenu.hpp is the Submenu class
- UI/Menu.cpp handles keypresses, navigation, some drawing, and other things
- UI/Menu.hpp is the CNativeMenu class
- UI/Drawing.cpp does the texture and text drawing for everything
*/
bool bInitialized = false;

bool crafting_boost = true;
bool craft_triple = false;

Prompt prSetText = 0;
std::string prSetTextString;
Prompt oldPrompt = 0;

std::map<Prompt, std::string> gPrompts;

struct craftprompt {
	bool craft_faster, craft_again, cook, cook_again, stow, craft;
	Prompt prompt;
	std::string text;

	void restore() {
		craft_faster = false;
		craft_again = false;
		cook = false;
		cook_again = false;
		stow = false;
		craft = false;
	}

	void reset() {
		craft_faster = false;
		craft_again = false;
		cook = false;
		cook_again = false;
		stow = false;
		craft = false;
		prompt = 0;
		text.clear();
	}
} crafting_prompt;
std::uint64_t skipping_frame;

void updateCurrentPrompt() {
	std::string promptText = gPrompts[crafting_prompt.prompt];
	crafting_prompt.text = promptText;

	if (promptText.empty()) {
		crafting_prompt.reset();
		return;
	}
	if (promptText == "CAMP_REC_COOK") {
		crafting_prompt.restore();
		crafting_prompt.cook = true;
	} else if (promptText == "CAMP_REC_MAKE") {
		crafting_prompt.restore();
		crafting_prompt.craft = true;
	} else if (promptText == "STOW_ITEM") {
		crafting_prompt.restore();
		crafting_prompt.stow = true;
	} else if (promptText == "CAMP_REC_MAKE_AGN") {
		crafting_prompt.restore();
		crafting_prompt.craft_again = true;
	} else if (promptText == "CAMP_REC_COOK_AGN") {
		crafting_prompt.restore();
		crafting_prompt.cook_again = true;
	} else if (promptText == "CRAFT_FASTER") {
		crafting_prompt.restore();
		crafting_prompt.craft_faster = true;
	}
}

void promptsAdd(Prompt prompt, std::string promptText) {
	if (promptText.empty()) {
		LOG("EMPTY PROMPT");
		return;
	}
	crafting_prompt.prompt = prompt;
	crafting_prompt.text = promptText;

	if (gPrompts.contains(prompt) && promptText != gPrompts[prompt]) {
		LOG("OLD PROMPT: ", prompt, ", text: ", gPrompts[prompt]);
		gPrompts[prompt] = promptText;
		LOG("NEW PROMPT: ", prompt, ", text: ", gPrompts[prompt]);
	} else {
		gPrompts[prompt] = promptText;
	}
	updateCurrentPrompt();
}

rage::scrThread** m_CurrentScriptThread;
using _getnativehandler = rage::scrNativeHandler (*)(rage::scrNativeHash hash);
_getnativehandler GetNativeHandler;

bool IsScript(Hash hash) {
	return m_CurrentScriptThread && *m_CurrentScriptThread && (*m_CurrentScriptThread)->m_scriptHash == hash;
}

bool hookPromptEnableHudContextFrame(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		if (ctx->get_arg<Hash>(0) == 0xE3FEFB3D) {
			skipping_frame = MISC::GET_FRAME_COUNT();
		}
	}
	return true;
}

bool hookPromptSetText(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = std::string(ctx->get_arg<const char*>(1));

		// if (skipping_frame == MISC::GET_FRAME_COUNT()) {
		//	LOG_INFO_SCRIPT("_UI_PROMPT_SET_TEXT   SKIP : prompt: ", prompt, ", text: ", promptText);
		// }else
		if (promptText == "CAMP_REC_COOK" || promptText == "CAMP_REC_COOK_AGN" || promptText == "CAMP_REC_MAKE" || promptText == "CAMP_REC_MAKE_AGN" || promptText == "STOW_ITEM" || promptText == "CRAFT_FASTER") {
			promptsAdd(prompt, promptText);
			if (oldPrompt != prompt) {
				oldPrompt = prompt;
				LOG_INFO_SCRIPT("_UI_PROMPT_SET_TEXT        : prompt: ", prompt, ", text: ", promptText);
			}
		}
		// Init map
		else if (promptText == "CAMP_FT_PROMPT") {
			gPrompts.clear();
		}
	}
	return true;
}

bool hookPromptRegisterEnd(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = gPrompts[prompt];
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			// if (crafting_prompt.craft_faster || crafting_prompt.cook || crafting_prompt.cook_again || crafting_prompt.craft || crafting_prompt.craft_again || crafting_prompt.stow) {
			if (crafting_prompt.craft_faster) {
				// if (HUD::_UI_PROMPT_HAS_HOLD_MODE(prompt) || HUD::_UI_PROMPT_HAS_HOLD_AUTO_FILL_MODE(prompt))
				HUD::_UI_PROMPT_SET_HOLD_AUTO_FILL_MODE(prompt, 10000, 1000);
				LOG_INFO_SCRIPT("_UI_PROMPT_REGISTER_END    : prompt: ", prompt, ", text: ", promptText, ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
			} else if (crafting_prompt.cook_again || crafting_prompt.craft_again || crafting_prompt.stow) {
				// if (HUD::_UI_PROMPT_HAS_HOLD_MODE(prompt) || HUD::_UI_PROMPT_HAS_HOLD_AUTO_FILL_MODE(prompt))
				HUD::_UI_PROMPT_SET_HOLD_AUTO_FILL_MODE(prompt, 5000, 1000);
				LOG_INFO_SCRIPT("_UI_PROMPT_REGISTER_END    : prompt: ", prompt, ", text: ", promptText, ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
			}
			// Disable ammo autocraft
			// else if (crafting_prompt.craft) {
			//	LOG_INFO_SCRIPT("_UI_PROMPT_REGISTER_END    : prompt: ", prompt, ", text: ", promptText, ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
			//}
			// TODO: test HUD::_UI_PROMPT_HAS_HOLD_MODE
			// TODO: test HUD::_UI_PROMPT_SET_STANDARD_MODE
		}
	}
	return true;
}

bool hookPromptIsJustPressed(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = gPrompts[prompt];
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			if (crafting_prompt.craft_faster) {
				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(prompt)) {
					LOG_INFO_SCRIPT("_UI_PROMPT_IS_JUST_PRESSED : prompt: ", prompt, ", text: ", gPrompts[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text, ", HAS_HOLD_MODE_COMPLETED");
					ctx->set_return_value<bool>(true);
					return false;
				}
			} else if (crafting_prompt.cook_again || crafting_prompt.craft_again || crafting_prompt.stow) {
				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(prompt)) {
					LOG_INFO_SCRIPT("_UI_PROMPT_IS_JUST_PRESSED : prompt: ", prompt, ", text: ", gPrompts[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text, ", HAS_HOLD_MODE_COMPLETED");
					ctx->set_return_value<bool>(true);
					return false;
				} /* else if (oldPrompt != prompt) {
					 oldPrompt = prompt;
					 LOG_INFO_SCRIPT("_UI_PROMPT_IS_JUST_PRESSED : prompt: ", prompt, ", text: ", gPrompts[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
				 }*/
			}
		}
	}
	return true;
}
bool hookPromptIsPressed(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			if (crafting_prompt.craft_faster || crafting_prompt.cook || crafting_prompt.cook_again || crafting_prompt.craft || crafting_prompt.craft_again || crafting_prompt.stow) {
				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(prompt)) {
					LOG_INFO_SCRIPT("_UI_PROMPT_IS_PRESSED      : prompt: ", prompt, ", text: ", gPrompts[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text, ", HAS_HOLD_MODE_COMPLETED");
					ctx->set_return_value<bool>(true);
					return false;
				} /* else if (oldPrompt != prompt) {
					 oldPrompt = prompt;
					 LOG_INFO_SCRIPT("_UI_PROMPT_IS_PRESSED      : prompt: ", prompt, ", text: ", gPrompts[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
				 }*/
			}
		}
	}
	return true;
}

void InitializeMenu() {
	g_Menu->AddSubmenu("AutoCraft", "", Submenu_EntryMenu, 8, [](Submenu* sub) {
		sub->AddBoolOption("AutoCraft", "", &crafting_boost);
		sub->AddBoolOption("3x Craft", "", &craft_triple);
	});

	LOG_INFO("Adding Hooks...");
	{
		NHOOK("_ENABLE_HUD_CONTEXT_THIS_FRAME", 0xC9CAEAEEC1256E54, {
			if (IsScript(954940763) || IsScript(2790161247))
				if (!hookPromptEnableHudContextFrame(ctx)) return;
			CALL("_ENABLE_HUD_CONTEXT_THIS_FRAME");
		});

		NHOOK("_UI_PROMPT_SET_TEXT", 0x5DD02A8318420DD7, {
			if (IsScript(954940763) || IsScript(2790161247))
				if (!hookPromptSetText(ctx)) return;
			CALL("_UI_PROMPT_SET_TEXT");
		});

		NHOOK("_UI_PROMPT_REGISTER_END", 0xF7AA2696A22AD8B9, {
			if (IsScript(954940763) || IsScript(2790161247))
				if (!hookPromptRegisterEnd(ctx)) return;
			CALL("_UI_PROMPT_REGISTER_END");
		});

		NHOOK("_UI_PROMPT_IS_JUST_PRESSED", 0x2787CC611D3FACC5, {
			if (IsScript(954940763) || IsScript(2790161247))
				if (hookPromptIsJustPressed(ctx) == false) return;
			CALL("_UI_PROMPT_IS_JUST_PRESSED");
		});
		// NHOOK("_UI_PROMPT_IS_JUST_PRESSED", 0x2787CC611D3FACC5, {
		//	if (!IsScript(954940763) && !IsScript(2790161247)) goto quit;
		//	if (crafting_boost) {
		//		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == ctx->get_arg<Prompt>(0)) {
		//			if (crafting_prompt.craft_faster || crafting_prompt.cook || crafting_prompt.cook_again || crafting_prompt.craft || crafting_prompt.craft_again || crafting_prompt.stow) {
		//				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(ctx->get_arg<Prompt>(0))) {
		//					LOG_INFO_SCRIPT("_UI_PROMPT_HAS_HOLD_MODE_COMPLETED");
		//					ctx->set_return_value<bool>(true);
		//					return;
		//				}
		//			}
		//		}
		//	}
		// quit:
		//	CALL("_UI_PROMPT_IS_JUST_PRESSED");
		// });

		NHOOK("_UI_PROMPT_IS_PRESSED", 0x21E60E230086697F, {
			if (IsScript(954940763) || IsScript(2790161247))
				if (!hookPromptIsPressed(ctx)) return;
			CALL("_UI_PROMPT_IS_PRESSED");
		});

		// Triple Crafting
		NHOOK("_INVENTORY_ADD_ITEM_WITH_GUID", 0xCB5D11F9508A928D, {
			if (!IsScript(954940763) && !IsScript(2790161247)) goto quit;

			if (craft_triple) {
				ctx->set_arg<int>(5, ctx->get_arg<int>(5) * 3);
			}

		quit:
			CALL("_INVENTORY_ADD_ITEM_WITH_GUID");
		});

		NHOOK("_INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID", 0xB4158C8C9A3B5DCE, {
			if (!IsScript(954940763) && !IsScript(2790161247)) goto quit;

			if (craft_triple) {
				ctx->set_arg<int>(2, ctx->get_arg<int>(2) * 3);
			}
		quit:
			CALL("_INVENTORY_REMOVE_INVENTORY_ITEM_WITH_ITEMID");
		});

		NHOOK("_REMOVE_AMMO_FROM_PED_BY_TYPE", 0xB6CFEC32E3742779, {
			if (!IsScript(954940763) && !IsScript(2790161247)) goto quit;

			if (craft_triple) {
				ctx->set_arg<int>(2, ctx->get_arg<int>(2) * 3);
			}
		quit:
			CALL("_REMOVE_AMMO_FROM_PED_BY_TYPE");
		});

		NHOOK("_ADD_AMMO_TO_PED_BY_TYPE", 0x106A811C6D3035F3, {
			if (!IsScript(954940763) && !IsScript(2790161247)) goto quit;

			if (craft_triple) {
				ctx->set_arg<int>(2, ctx->get_arg<int>(2) * 3);
			}
		quit:
			CALL("_ADD_AMMO_TO_PED_BY_TYPE");
		});
	}
	LOG_INFO("Hooks initialized.");

	bInitialized = true;
}

void NativeMain() {
	return;
}

#pragma warning(disable : 28159)
void WaitAndDraw(unsigned ms) {
	DWORD time = GetTickCount() + ms;
	bool waited = false;
	while (GetTickCount() < time || !waited) {
		WAIT(0);
		waited = true;
		if (g_Menu) {
			g_Menu->Update();
		}
	}
}
#pragma warning(default : 28159)

void ScriptMain() {
#if ALLOCATE_CONSOLE
	AllocateConsole("Debug");
#endif

#if ENABLE_LOGGING
	logFile.open("AutoCraft.log");
#endif

	scanner sc = scanner(nullptr);
	m_CurrentScriptThread = sc.scan("48 89 2D ? ? ? ? 48 89 2D ? ? ? ? 48 8B 04 F9").Add(3).Rip().As<rage::scrThread**>();
	GetNativeHandler = sc.scan("E8 ? ? ? ? 42 8B 9C FE").Add(1).Rip().As<_getnativehandler>();

	if (!g_Menu) g_Menu = std::make_unique<CNativeMenu>();
	if (!g_EventHandler) g_EventHandler = std::make_unique<CEventHandler>();
	if (!g_HookHandler) g_HookHandler = std::make_unique<CHookHandler>();

	if (!bInitialized) InitializeMenu();  // Make sure to call InitializeMenu() before calling any other CNativeMenu (g_Menu) function

	g_Menu->GetSubmenu(Submenu_EntryMenu)->GetOption(g_Menu->GetSubmenu(Submenu_EntryMenu)->GetNumberOfOptions() - 1)->Execute();

	g_Menu->GoToSubmenu(Submenu_EntryMenu);	 // We only need to do this manually ONCE. It's automatic. See comment inside function.

	if (!UIUtil::GetScreenDimensions()) {
		LOG_WARN("Failed to get Red Dead Redemption 2 game window dimensions. The UI may be sized incorrectly.");
	}

	while (true) {
		// This is required. Do not remove.
		// This makes the menu render everything.
		g_Menu->Update();
		g_EventHandler->Tick();

		WAIT(0);
	}
}