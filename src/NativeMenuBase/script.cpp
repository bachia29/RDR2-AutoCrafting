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
#include "Logger.h"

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

// Keep track of the current prompt on the page that must be set to autofill
struct craftprompt {
	bool craft_faster, craft_again, cook, cook_again, stow, craft;
	Prompt prompt;
	std::string text;

	void restore() {
		craft_faster = false;
		craft_again = false;
		cook_again = false;
		stow = false;
		prompt = 0;
		text.clear();
	}
} crafting_prompt;
std::uint64_t skipping_frame;

// Associate prompt text to prompt id for debug purposes
std::map<Prompt, std::string> gPromptsM;
// The vector keeps the prompts in the order they are added in
std::vector<Prompt> gPromptsV;
const int gPromptsMaxSize = 10;

Logger logger("AutoCraft.log", Logger::L_DEBUG);

void updateCurrentPrompt(Prompt prompt, std::string text) {
	// Updating prompt id and text
	crafting_prompt.restore();
	crafting_prompt.prompt = prompt;
	crafting_prompt.text = text;

	// Updating prompt type
	if (text == "STOW_ITEM") {
		crafting_prompt.stow = true;
	} else if (text == "CAMP_REC_MAKE_AGN") {
		crafting_prompt.craft_again = true;
	} else if (text == "CAMP_REC_COOK_AGN") {
		crafting_prompt.cook_again = true;
	} else if (text == "CRAFT_FASTER") {
		crafting_prompt.craft_faster = true;
	}
}

void promptsPrint() {
	for (Prompt p : gPromptsV)
		logger.print(p, " ", gPromptsM[p]);
	logger.print("");
}

void promptsAdd(Prompt prompt, std::string promptText) {
	if (gPromptsM.contains(prompt)) {
		if (promptText != gPromptsM[prompt])
			// Replace existing prompt with new text
			gPromptsM[prompt] = promptText;
	} else {
		// Map not full so add new prompt
		if (gPromptsM.size() < gPromptsMaxSize) {
			gPromptsV.push_back(prompt);
			gPromptsM[prompt] = promptText;
		} else {
			// Map full : remove first prompt from map and vector then add new prompt
			Prompt p = gPromptsV.front();
			gPromptsV.erase(gPromptsV.begin());
			gPromptsM.erase(p);
			gPromptsV.push_back(prompt);
			gPromptsM[prompt] = promptText;
		}
	}
}

rage::scrThread** m_CurrentScriptThread;
using _getnativehandler = rage::scrNativeHandler (*)(rage::scrNativeHash hash);
_getnativehandler GetNativeHandler;

bool IsScript(Hash hash) {
	return m_CurrentScriptThread && *m_CurrentScriptThread && (*m_CurrentScriptThread)->m_scriptHash == hash;
}

bool hookPromptEnableHudContextFrame(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		if (ctx->get_arg<Hash>(0) == 0xE3FEFB3D)
			skipping_frame = MISC::GET_FRAME_COUNT();
	}
	return true;
}

bool hookPromptSetText(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = std::string(ctx->get_arg<const char*>(1));

		// Prompts eligible for SET_HOLD_AUTO_FILL_MODE
		if (promptText == "CAMP_REC_COOK_AGN" || promptText == "CAMP_REC_MAKE_AGN" || promptText == "STOW_ITEM" || promptText == "CRAFT_FASTER") {
			updateCurrentPrompt(prompt, promptText);
			logger.log(Logger::L_DEBUG, "_UI_PROMPT_SET_TEXT        : prompt: ", prompt, ", text: ", promptText);
		}
		promptsAdd(prompt, promptText);
	}
	return true;
}

bool hookPromptRegisterEnd(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = gPromptsM[prompt];
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			// CRAFT_FASTER, CAMP_REC_COOK_AGN and CAMP_REC_MAKE_AGN share the same prompt id, they cannot have different timings
			if (crafting_prompt.craft_faster || crafting_prompt.cook_again || crafting_prompt.craft_again) {
				// time values under 4000-5000 may induce animation issue or quickly disappearing prompts
				HUD::_UI_PROMPT_SET_HOLD_AUTO_FILL_MODE(prompt, 6000, 1500);
			} else if (crafting_prompt.stow) {
				HUD::_UI_PROMPT_SET_HOLD_AUTO_FILL_MODE(prompt, 4000, 1500);
			}
			logger.log(Logger::L_DEBUG, "_UI_PROMPT_REGISTER_END    : prompt: ", prompt, ", text: ", promptText, ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
		}
	}
	return true;
}

bool hookPromptIsJustPressed(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		std::string promptText = gPromptsM[prompt];
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			if (crafting_prompt.craft_faster || crafting_prompt.cook_again || crafting_prompt.craft_again || crafting_prompt.stow) {
				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(prompt)) {
					logger.log(Logger::L_DEBUG, "_UI_PROMPT_IS_JUST_PRESSED : prompt: ", prompt, ", text: ", gPromptsM[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
					ctx->set_return_value<bool>(true);
					return false;
				}
			}
		}
	}
	return true;
}

// STOW_ITEM prompts for Brew type recipes has a _UI_PROMPT_IS_PRESSED event (instead of _UI_PROMPT_IS_JUST_PRESSED)
bool hookPromptIsPressed(rage::scrNativeCallContext* ctx) {
	if (crafting_boost) {
		Prompt prompt = ctx->get_arg<Prompt>(0);
		if (crafting_prompt.prompt != 0 && crafting_prompt.prompt == prompt) {
			if (crafting_prompt.craft_faster || crafting_prompt.cook_again || crafting_prompt.craft_again || crafting_prompt.stow) {
				if (HUD::_UI_PROMPT_HAS_HOLD_MODE_COMPLETED(prompt)) {
					logger.log(Logger::L_DEBUG, "_UI_PROMPT_IS_PRESSED      : prompt: ", prompt, ", text: ", gPromptsM[crafting_prompt.prompt], ", crafting_prompt: ", crafting_prompt.prompt, ", text: ", crafting_prompt.text);
					ctx->set_return_value<bool>(true);
					return false;
				}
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

	logger.log(Logger::L_INFO, "Adding Hooks...");
	{
#pragma warning(disable : 4101)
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
				if (!hookPromptIsJustPressed(ctx)) return;
			CALL("_UI_PROMPT_IS_JUST_PRESSED");
		});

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
#pragma warning(default : 4101)
	}
	logger.log(Logger::L_INFO, "Hooks initialized.");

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
		logger.log(Logger::L_WARNING, "Failed to get Red Dead Redemption 2 game window dimensions. The UI may be sized incorrectly.");
	}

	while (true) {
		// This is required. Do not remove.
		// This makes the menu render everything.
		g_Menu->Update();
		g_EventHandler->Tick();

		WAIT(0);
	}
}

// TODO: use objects
// TODO: reduce boolean count in craftprompt struct
// TODO: remove some macro
// TODO: reduce exe size
// TODO: remove menu/windows and other stuff
// TODO: .ini file