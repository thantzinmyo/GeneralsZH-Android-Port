/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2025 Electronic Arts Inc.
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

// GeneralsX @feature Android port 13/11/2026 The single-player cheat menu, opened by the Cheats button
// of the in-game Options (OptionsMenu.cpp), which exists only in a game against the computer
// (GXSinglePlayerCheat::menuAvailable). Each button sends MSG_GX_SINGLE_PLAYER_CHEAT; the game logic
// applies it (GameLogicDispatch.cpp). The popup is built here rather than from a .wnd, in the look of
// the Options screen beneath it (GXWindowLook), as the Extras popup is.
//
// AIO HUB PSM v5 (17/12/2026): a floating "AIO Cheat" button from the shell through every game mode
// (EnsureFloatingCheatButton, called every frame from GameClient::update). Tapping it opens the
// "AIO Hub PSM" panel: the three toggles as left/right on/off switches, the rest as buttons, and a
// small AIO HUB PSM info footer. The panel opens anywhere, but the cheat controls are enabled only
// in a game against the computer -- never against another human player (the v2 rule, unchanged).

#include "PreRTS.h"
#include "Common/MessageStream.h"
#include "Common/NameKeyGenerator.h"
#include "Common/Registry.h"
#include "GameClient/Display.h"
#include "GameClient/DisplayString.h"
#include "GameClient/DisplayStringManager.h"
#include "GameClient/Gadget.h"
#include "GameClient/GadgetPushButton.h"
#include "GameClient/GadgetStaticText.h"
#include "GameClient/GameFont.h"
#include "GameClient/GameWindow.h"
#include "GameClient/GameWindowManager.h"
#include "GameClient/GUICallbacks.h"
#include "GameClient/GXWindowLook.h"
#include "GameClient/InGameUI.h"
#include "GameClient/Mouse.h"
#include "GameLogic/GXSinglePlayerCheat.h"
#include <cstdint>
#include <cstdlib>
#include <cstring>

namespace
{
	// Title, +money, instant build on/off, reveal map, +1 General's point, Close, the Options
	// button, unlimited power on/off, unlock all sciences, reset special powers, god mode on/off,
	// promote selected, set rank to 5 stars. v3/v4: the new cheats are in English in every language row for now; the
	// original cheats keep their translations.
	struct CheatTexts { const char *language; const wchar_t *text[16]; };
	const CheatTexts kCheatTexts[] = {
		{ "english", { L"CHEATS", L"+100000 money", L"Instant build: ON", L"Instant build: OFF", L"Reveal map", L"+1 General's point", L"Close", L"Cheats", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "russian", { L"ЧИТЫ", L"+100000 денег", L"Мгновенная постройка: ВКЛ", L"Мгновенная постройка: ВЫКЛ", L"Открыть карту", L"+1 очко генерала", L"Закрыть", L"Читы", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "ukrainian", { L"ЧИТИ", L"+100000 грошей", L"Миттєве будівництво: УВІМК", L"Миттєве будівництво: ВИМК", L"Відкрити карту", L"+1 очко генерала", L"Закрити", L"Чити", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "interslavic", { L"ČITY", L"+100000 pěnęzej", L"Momentalna gradnja: VKL", L"Momentalna gradnja: IZKL", L"Odkryti kartu", L"+1 točka generala", L"Zatvoriti", L"Čity", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "german", { L"CHEATS", L"+100000 Geld", L"Sofortbau: AN", L"Sofortbau: AUS", L"Karte aufdecken", L"+1 Generalspunkt", L"Schließen", L"Cheats", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "french", { L"TRICHES", L"+100000 crédits", L"Construction instantanée : OUI", L"Construction instantanée : NON", L"Révéler la carte", L"+1 point de général", L"Fermer", L"Triches", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "spanish", { L"TRUCOS", L"+100000 de dinero", L"Construcción instantánea: SÍ", L"Construcción instantánea: NO", L"Revelar mapa", L"+1 punto de general", L"Cerrar", L"Trucos", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "brazilian", { L"TRAPAÇAS", L"+100000 de dinheiro", L"Construção instantânea: SIM", L"Construção instantânea: NÃO", L"Revelar mapa", L"+1 ponto de general", L"Fechar", L"Trapaças", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "polish", { L"KODY", L"+100000 pieniędzy", L"Natychmiastowa budowa: WŁ.", L"Natychmiastowa budowa: WYŁ.", L"Odkryj mapę", L"+1 punkt generała", L"Zamknij", L"Kody", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "chinese", { L"作弊", L"+100000 资金", L"瞬间建造：开", L"瞬间建造：关", L"显示全图", L"+1 将军点数", L"关闭", L"作弊", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "korean", { L"치트", L"+100000 자금", L"즉시 건설: 켜짐", L"즉시 건설: 꺼짐", L"지도 공개", L"+1 장군 포인트", L"닫기", L"치트", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "arabic", { L"الغش", L"+100000 مال", L"بناء فوري: تشغيل", L"بناء فوري: إيقاف", L"كشف الخريطة", L"+1 نقطة جنرال", L"إغلاق", L"غش", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
		{ "persian", { L"تقلب", L"+100000 پول", L"ساخت فوری: روشن", L"ساخت فوری: خاموش", L"نمایش کل نقشه", L"+1 امتیاز ژنرال", L"بستن", L"تقلب", L"Unlimited power: ON", L"Unlimited power: OFF", L"Unlock all sciences", L"Reset special powers", L"God mode: ON", L"God mode: OFF", L"Promote selected to Heroic", L"Set rank to 5 stars" } },
	};

	const CheatTexts &cheatTexts()
	{
		const char *pack = getenv("GENERALSX_TEXT_LANGUAGE");
		AsciiString language = (pack != nullptr && pack[0] != '\0') ? AsciiString(pack) : GetRegistryLanguage();
		language.toLower();
		for (Int i = 0; i < (Int)(sizeof(kCheatTexts) / sizeof(kCheatTexts[0])); ++i)
			if (language.compare(kCheatTexts[i].language) == 0)
				return kCheatTexts[i];
		return kCheatTexts[0];
	}

	const Int kButtons = GXSinglePlayerCheat::COUNT + 1; // the cheats and Close
	GameWindow *s_popup = nullptr;
	GameWindow *s_hiddenOptions = nullptr;
	GameWindow *s_buttons[kButtons] = {};
	IRegion2D s_panel = { { 0, 0 }, { 0, 0 } };
	Color s_dim = GameMakeColor(0, 0, 0, 160);
	// Toggles as the menu shows them: the logic applies a toggle on its next frame, and the game is
	// paused under Options, so toggles sent on this frame are counted here until the frame advances.
	// s_pendingToggles is a mask of the toggles flipped an odd number of times this frame:
	// bit 1 instant build, bit 2 unlimited power, bit 4 god mode.
	Int s_pendingToggles = 0;
	UnsignedInt s_pendingFrame = 0;
	// AIO HUB PSM v5: whether the cheats were usable when the panel opened (controls grey out
	// in the shell / lobby / a game with another human), and where the title/info lines draw.
	Bool s_availableAtOpen = FALSE;
	IRegion2D s_titleRect = { { 0, 0 }, { 0, 0 } };
	IRegion2D s_noteRect = { { 0, 0 }, { 0, 0 } };
	IRegion2D s_infoRect = { { 0, 0 }, { 0, 0 } };

	// AIO HUB PSM gold on black.
	const Color kAioGold = GameMakeColor(255, 190, 1, 255);
	const Color kAioBlack = GameMakeColor(8, 8, 8, 238);
	const Color kAioPanel = GameMakeColor(14, 14, 14, 246);
	const Color kAioRow = GameMakeColor(30, 30, 30, 255);
	const Color kAioRowOff = GameMakeColor(20, 20, 20, 255);
	const Color kAioWhite = GameMakeColor(255, 255, 255, 255);
	const Color kAioGrey = GameMakeColor(150, 150, 150, 255);
	const Color kAioSwitchOff = GameMakeColor(74, 74, 74, 255);

	GameFont *cheatFont()
	{
		if (!TheDisplay)
			return nullptr;
		Int size = TheDisplay->getHeight() * 15 / 600;
		if (size < 10)
			size = 10;
		if (size > 42)
			size = 42;
		static GameFont *cached = nullptr;
		static Int cachedSize = 0;
		if (cached && cachedSize == size)
			return cached;
		GameFont *font = nullptr;
		if (GameWindow *exemplar = GXWindowLook::exemplar("OptionsMenu.wnd:ButtonAccept", GWS_PUSH_BUTTON))
			font = exemplar->winGetFont();
		if (!font && TheFontLibrary)
			font = TheFontLibrary->getFont(AsciiString("Arial"), size, TRUE);
		if (font)
		{
			cached = font;
			cachedSize = size;
		}
		return font;
	}

	void drawTextAt(Int x, Int y, Int w, Int h, const UnicodeString &text, Color color, Bool centered)
	{
		if (!TheDisplay || !TheDisplayStringManager)
			return;
		GameFont *font = cheatFont();
		if (!font)
			return;
		DisplayString *ds = TheDisplayStringManager->newDisplayString();
		if (!ds)
			return;
		ds->setFont(font);
		ds->setText(text);
		Int textW = 0, textH = 0;
		ds->getSize(&textW, &textH);
		const Int tx = centered ? x + (w - textW) / 2 : x + h / 3;
		const Int ty = y + (h - textH) / 2;
		ds->draw(tx, ty, color, GameMakeColor(0, 0, 0, 255));
		TheDisplayStringManager->freeDisplayString(ds);
	}

	void drawTextIn(GameWindow *window, const UnicodeString &text, Color color, Bool centered)
	{
		Int x = 0, y = 0, w = 0, h = 0;
		window->winGetScreenPosition(&x, &y);
		window->winGetSize(&w, &h);
		drawTextAt(x, y, w, h, text, color, centered);
	}

	Bool instantBuildShown()
	{
		Player *player = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
		Bool on = player && player->buildsInstantly();
		if (TheGameLogic && TheGameLogic->getFrame() == s_pendingFrame && (s_pendingToggles & 1))
			on = !on;
		return on;
	}

	Bool powerShown()
	{
		Player *player = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
		Bool on = GXSinglePlayerCheat::unlimitedPowerOn(player);
		if (TheGameLogic && TheGameLogic->getFrame() == s_pendingFrame && (s_pendingToggles & 2))
			on = !on;
		return on;
	}

	Bool godShown()
	{
		Player *player = ThePlayerList ? ThePlayerList->getLocalPlayer() : nullptr;
		Bool on = GXSinglePlayerCheat::godModeOn(player);
		if (TheGameLogic && TheGameLogic->getFrame() == s_pendingFrame && (s_pendingToggles & 4))
			on = !on;
		return on;
	}

	// v5: the switch rows draw their own state (instantBuildShown/powerShown/godShown, pending
	// mask included), so there is no label to refresh after a tap.
	void setInstantLabel() {}
	void setPowerLabel() {}
	void setGodLabel() {}

	Bool isToggleCheat(Int cheat)
	{
		return cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD
			|| cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER
			|| cheat == GXSinglePlayerCheat::TOGGLE_GOD_MODE;
	}

	Bool toggleShownOn(Int cheat)
	{
		if (cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD)
			return instantBuildShown();
		if (cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER)
			return powerShown();
		return godShown();
	}

	const wchar_t *rowLabel(Int cheat, const CheatTexts &t)
	{
		switch (cheat)
		{
			case GXSinglePlayerCheat::ADD_CASH: return t.text[1];
			case GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD: return L"Instant build";
			case GXSinglePlayerCheat::REVEAL_MAP: return t.text[4];
			case GXSinglePlayerCheat::ADD_GENERAL_POINT: return t.text[5];
			case GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER: return L"Unlimited power";
			case GXSinglePlayerCheat::UNLOCK_ALL_SCIENCES: return t.text[10];
			case GXSinglePlayerCheat::RESET_SPECIAL_POWERS: return t.text[11];
			case GXSinglePlayerCheat::TOGGLE_GOD_MODE: return L"God mode";
			case GXSinglePlayerCheat::PROMOTE_SELECTED: return t.text[14];
			case GXSinglePlayerCheat::SET_RANK_5: return t.text[15];
			default: return t.text[6]; // Close
		}
	}

	// One panel row: a one-shot button (centred label), or a toggle row (label left, left/right
	// on/off switch right -- gold with the knob right when on, grey with the knob left when off).
	void rowDraw(GameWindow *window, WinInstanceData *)
	{
		if (!TheDisplay)
			return;
		const Int cheat = (Int)(intptr_t)window->winGetUserData();
		Int x = 0, y = 0, w = 0, h = 0;
		window->winGetScreenPosition(&x, &y);
		window->winGetSize(&w, &h);
		const Bool enabled = s_availableAtOpen || cheat == GXSinglePlayerCheat::COUNT;
		TheDisplay->drawFillRect(x, y, w, h, enabled ? kAioRow : kAioRowOff);
		TheDisplay->drawOpenRect(x, y, w, h, 1.0f, enabled ? kAioGold : kAioSwitchOff);
		const CheatTexts &t = cheatTexts();
		const Color textColor = enabled ? kAioWhite : kAioGrey;
		if (!isToggleCheat(cheat))
		{
			drawTextAt(x, y, w, h, UnicodeString(rowLabel(cheat, t)),
				cheat == GXSinglePlayerCheat::COUNT ? kAioGold : textColor, TRUE);
			return;
		}
		drawTextAt(x, y, w, h, UnicodeString(rowLabel(cheat, t)), textColor, FALSE);
		const Bool on = enabled && toggleShownOn(cheat);
		const Int pillH = h * 62 / 100;
		const Int pillW = pillH * 2;
		const Int pillX = x + w - pillW - h / 4;
		const Int pillY = y + (h - pillH) / 2;
		TheDisplay->drawFillRect(pillX, pillY, pillW, pillH, on ? kAioGold : kAioSwitchOff);
		const Int knob = pillH - 4;
		const Int knobX = on ? pillX + pillW - knob - 2 : pillX + 2;
		TheDisplay->drawFillRect(knobX, pillY + 2, knob, knob, kAioWhite);
		drawTextAt(pillX, pillY, pillW, pillH, UnicodeString(on ? L"ON" : L"OFF"),
			on ? kAioBlack : kAioWhite, TRUE);
	}

	void floatDraw(GameWindow *window, WinInstanceData *)
	{
		if (!TheDisplay)
			return;
		Int x = 0, y = 0, w = 0, h = 0;
		window->winGetScreenPosition(&x, &y);
		window->winGetSize(&w, &h);
		TheDisplay->drawFillRect(x, y, w, h, kAioBlack);
		TheDisplay->drawOpenRect(x, y, w, h, 2.0f, kAioGold);
		drawTextAt(x, y, w, h, UnicodeString(L"AIO Cheat"), kAioGold, TRUE);
	}

	void floatContainerDraw(GameWindow *, WinInstanceData *)
	{
	}

	void popupDraw(GameWindow *, WinInstanceData *)
	{
		if (!TheDisplay)
			return;
		TheDisplay->drawFillRect(0, 0, TheDisplay->getWidth(), TheDisplay->getHeight(), s_dim);
		const Int x0 = s_panel.lo.x, y0 = s_panel.lo.y;
		const Int w = s_panel.hi.x - x0, h = s_panel.hi.y - y0;
		TheDisplay->drawFillRect(x0, y0, w, h, kAioPanel);
		TheDisplay->drawOpenRect(x0, y0, w, h, 2.0f, kAioGold);
		// Title, the vs-AI note when the cheats are unusable here, and the AIO info footer.
		drawTextAt(s_titleRect.lo.x, s_titleRect.lo.y,
			s_titleRect.hi.x - s_titleRect.lo.x, s_titleRect.hi.y - s_titleRect.lo.y,
			UnicodeString(L"AIO Hub PSM"), kAioGold, TRUE);
		if (s_noteRect.hi.y > s_noteRect.lo.y)
			drawTextAt(s_noteRect.lo.x, s_noteRect.lo.y,
				s_noteRect.hi.x - s_noteRect.lo.x, s_noteRect.hi.y - s_noteRect.lo.y,
				UnicodeString(L"Cheats work in a game vs AI"), kAioGrey, TRUE);
		const Int infoH = (s_infoRect.hi.y - s_infoRect.lo.y) / 2;
		drawTextAt(s_infoRect.lo.x, s_infoRect.lo.y, s_infoRect.hi.x - s_infoRect.lo.x, infoH,
			UnicodeString(L"AIO HUB PSM - Premium Service Myanmar"), kAioGold, TRUE);
		drawTextAt(s_infoRect.lo.x, s_infoRect.lo.y + infoH, s_infoRect.hi.x - s_infoRect.lo.x, infoH,
			UnicodeString(L"Telegram @aiohubpsmshop - Admin @DoubleT2245"), kAioGrey, TRUE);
	}

	void sendCheat(Int cheat)
	{
		if (!GXSinglePlayerCheat::menuAvailable() || !TheMessageStream)
			return;
		GameMessage *msg = TheMessageStream->appendMessage(GameMessage::MSG_GX_SINGLE_PLAYER_CHEAT);
		msg->appendIntegerArgument(cheat);
		const CheatTexts &t = cheatTexts();
		if (cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD
			|| cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER
			|| cheat == GXSinglePlayerCheat::TOGGLE_GOD_MODE)
		{
			const UnsignedInt frame = TheGameLogic->getFrame();
			if (frame != s_pendingFrame)
			{
				s_pendingFrame = frame;
				s_pendingToggles = 0;
			}
			Int bit = cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD ? 1
				: cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER ? 2 : 4;
			s_pendingToggles ^= bit;
			if (cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD)
				setInstantLabel();
			else if (cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER)
				setPowerLabel();
			else
				setGodLabel();
		}
		const wchar_t *said = cheat == GXSinglePlayerCheat::ADD_CASH ? t.text[1]
			: cheat == GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD ? (instantBuildShown() ? t.text[2] : t.text[3])
			: cheat == GXSinglePlayerCheat::REVEAL_MAP ? t.text[4]
			: cheat == GXSinglePlayerCheat::ADD_GENERAL_POINT ? t.text[5]
			: cheat == GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER ? (powerShown() ? t.text[8] : t.text[9])
			: cheat == GXSinglePlayerCheat::UNLOCK_ALL_SCIENCES ? t.text[10]
			: cheat == GXSinglePlayerCheat::RESET_SPECIAL_POWERS ? t.text[11]
			: cheat == GXSinglePlayerCheat::TOGGLE_GOD_MODE ? (godShown() ? t.text[12] : t.text[13])
			: cheat == GXSinglePlayerCheat::PROMOTE_SELECTED ? t.text[14]
			: cheat == GXSinglePlayerCheat::SET_RANK_5 ? t.text[15] : t.text[5];
		if (TheInGameUI)
			TheInGameUI->messageNoFormat(UnicodeString(said));
		fprintf(stderr, "[GX-CHEAT] menu sent cheat %d\n", cheat);
	}

	WindowMsgHandledType popupSystem(GameWindow *window, UnsignedInt msg, WindowMsgData mData1, WindowMsgData mData2)
	{
		switch (msg)
		{
			case GWM_INPUT_FOCUS:
				if (mData1 == TRUE)
					*(Bool *)mData2 = TRUE;
				return MSG_HANDLED;
			case GBM_SELECTED:
			{
				GameWindow *control = (GameWindow *)mData1;
				for (Int i = 0; i < kButtons; ++i)
				{
					if (control != s_buttons[i])
						continue;
					if (i == GXSinglePlayerCheat::COUNT)
						CloseCheatMenu();
					else
						sendCheat(i);
					return MSG_HANDLED;
				}
				break;
			}
			default:
				break;
		}
		return MSG_IGNORED;
	}

	// Floating button drag state: press-and-drag moves the icon anywhere on screen, a plain
	// tap opens the panel. Position is kept as permille of the screen so a layout teardown
	// (or a resolution change) recreates it where the player left it.
	Int s_floatPermilleX = -1, s_floatPermilleY = -1;
	Bool s_dragging = FALSE;
	Bool s_dragMoved = FALSE;
	Int s_dragStartMouseX = 0, s_dragStartMouseY = 0;
	Int s_dragStartWinX = 0, s_dragStartWinY = 0;
	UnsignedInt s_frameTick = 0;
	UnsignedInt s_lastDragTick = 0;

	WindowMsgHandledType floatSystem(GameWindow *window, UnsignedInt msg, WindowMsgData, WindowMsgData)
	{
		if (msg == GGM_LEFT_DRAG && TheMouse && TheDisplay)
		{
			const ICoord2D pos = TheMouse->getMouseStatus()->pos;
			if (!s_dragging)
			{
				s_dragging = TRUE;
				s_dragMoved = FALSE;
				s_dragStartMouseX = pos.x;
				s_dragStartMouseY = pos.y;
				window->winGetScreenPosition(&s_dragStartWinX, &s_dragStartWinY);
			}
			const Int dx = pos.x - s_dragStartMouseX;
			const Int dy = pos.y - s_dragStartMouseY;
			const Int threshold = TheDisplay->getHeight() * 10 / 600;
			if (dx > threshold || dx < -threshold || dy > threshold || dy < -threshold)
				s_dragMoved = TRUE;
			if (s_dragMoved)
			{
				Int w = 0, h = 0;
				window->winGetSize(&w, &h);
				Int nx = s_dragStartWinX + dx;
				Int ny = s_dragStartWinY + dy;
				if (nx < 0) nx = 0;
				if (ny < 0) ny = 0;
				if (nx > TheDisplay->getWidth() - w) nx = TheDisplay->getWidth() - w;
				if (ny > TheDisplay->getHeight() - h) ny = TheDisplay->getHeight() - h;
				window->winSetPosition(nx, ny);
				s_floatPermilleX = TheDisplay->getWidth() ? nx * 1000 / TheDisplay->getWidth() : 0;
				s_floatPermilleY = TheDisplay->getHeight() ? ny * 1000 / TheDisplay->getHeight() : 0;
			}
			s_lastDragTick = s_frameTick;
			return MSG_HANDLED;
		}
		if (msg == GBM_SELECTED)
		{
			const Bool wasDrag = s_dragMoved;
			s_dragging = FALSE;
			s_dragMoved = FALSE;
			if (!wasDrag)
				OpenCheatMenu();
			return MSG_HANDLED;
		}
		return MSG_IGNORED;
	}
}

UnicodeString CheatMenuButtonLabel()
{
	return UnicodeString(cheatTexts().text[7]);
}

Bool CheatMenuAvailable()
{
	return GXSinglePlayerCheat::menuAvailable();
}

void CloseCheatMenu()
{
	if (!s_popup)
		return;
	GameWindow *popup = s_popup;
	s_popup = nullptr;
	TheWindowManager->winUnsetModal(popup);
	TheWindowManager->winDestroy(popup);
	for (Int i = 0; i < kButtons; ++i)
		s_buttons[i] = nullptr;
	if (s_hiddenOptions)
	{
		s_hiddenOptions->winHide(FALSE);
		s_hiddenOptions = nullptr;
	}
	if (GameWindow *options = GXWindowLook::byName("OptionsMenu.wnd:OptionsMenuParent"))
		TheWindowManager->winSetFocus(options);
}

void OpenCheatMenu()
{
	if (s_popup || !TheWindowManager || !TheDisplay)
		return;
	const Int width = TheDisplay->getWidth(), height = TheDisplay->getHeight();
	s_availableAtOpen = CheatMenuAvailable();

	// The dimming of the Options screen when it is up, plain dark otherwise.
	if (GameWindow *options = GXWindowLook::optionsRoot())
		s_dim = options->winGetInstanceData()->m_enabledDrawData[0].color;

	WinInstanceData inst;
	inst.init();
	inst.m_style = GWS_USER_WINDOW;
	s_popup = TheWindowManager->winCreate(nullptr, WIN_STATUS_ENABLED, 0, 0, width, height, popupSystem, &inst);
	if (!s_popup)
		return;
	s_popup->winSetDrawFunc(popupDraw);

	// One column in the middle: title, (note), the three switches, the one-shot cheats,
	// the AIO info footer, a gap, Close.
	static const Int kRowOrder[] = {
		GXSinglePlayerCheat::TOGGLE_INSTANT_BUILD,
		GXSinglePlayerCheat::TOGGLE_UNLIMITED_POWER,
		GXSinglePlayerCheat::TOGGLE_GOD_MODE,
		GXSinglePlayerCheat::ADD_CASH,
		GXSinglePlayerCheat::REVEAL_MAP,
		GXSinglePlayerCheat::ADD_GENERAL_POINT,
		GXSinglePlayerCheat::UNLOCK_ALL_SCIENCES,
		GXSinglePlayerCheat::RESET_SPECIAL_POWERS,
		GXSinglePlayerCheat::PROMOTE_SELECTED,
		GXSinglePlayerCheat::SET_RANK_5,
	};
	const Int rowCount = (Int)(sizeof(kRowOrder) / sizeof(kRowOrder[0]));
	const Int rowH = height * 30 / 600, gap = height * 6 / 600, margin = height * 16 / 600;
	const Int colW = width * 360 / 800;
	const Int noteH = s_availableAtOpen ? 0 : rowH * 4 / 5 + gap;
	const Int infoH = rowH * 7 / 5;
	const Int panelH = margin * 2 + rowH + gap + noteH
		+ rowCount * (rowH + gap) + infoH + gap + gap + rowH;
	const Int x0 = (width - colW) / 2, y0 = (height - panelH) / 2;
	s_panel.lo.x = x0 - margin; s_panel.lo.y = y0;
	s_panel.hi.x = x0 + colW + margin; s_panel.hi.y = y0 + panelH;
	GameFont *font = cheatFont();

	Int y = y0 + margin;
	s_titleRect.lo.x = x0; s_titleRect.lo.y = y;
	s_titleRect.hi.x = x0 + colW; s_titleRect.hi.y = y + rowH;
	y += rowH + gap;
	if (noteH > 0)
	{
		s_noteRect.lo.x = x0; s_noteRect.lo.y = y;
		s_noteRect.hi.x = x0 + colW; s_noteRect.hi.y = y + noteH - gap;
		y += noteH;
	}
	else
	{
		s_noteRect.lo.y = s_noteRect.hi.y = 0;
	}
	for (Int r = 0; r < rowCount + 1; ++r)
	{
		const Int cheat = r < rowCount ? kRowOrder[r] : GXSinglePlayerCheat::COUNT;
		if (cheat == GXSinglePlayerCheat::COUNT)
		{
			s_infoRect.lo.x = x0; s_infoRect.lo.y = y;
			s_infoRect.hi.x = x0 + colW; s_infoRect.hi.y = y + infoH;
			y += infoH + gap + gap;
		}
		WinInstanceData buttonInst;
		buttonInst.init();
		buttonInst.m_style = GWS_PUSH_BUTTON | GWS_MOUSE_TRACK;
		GameWindow *button = TheWindowManager->gogoGadgetPushButton(s_popup, WIN_STATUS_ENABLED, x0, y, colW, rowH,
			&buttonInst, font, FALSE);
		if (button)
		{
			button->winSetUserData((void *)(intptr_t)cheat);
			button->winSetDrawFunc(rowDraw);
			if (!s_availableAtOpen && cheat != GXSinglePlayerCheat::COUNT)
				button->winEnable(FALSE);
		}
		s_buttons[cheat] = button;
		y += rowH + gap;
	}

	s_hiddenOptions = GXWindowLook::optionsRoot();
	if (s_hiddenOptions && !s_hiddenOptions->winIsHidden())
		s_hiddenOptions->winHide(TRUE);
	else
		s_hiddenOptions = nullptr;
	s_popup->winBringToTop();
	TheWindowManager->winSetModal(s_popup);
	TheWindowManager->winSetFocus(s_popup);
	fprintf(stderr, "[GX-CHEAT] menu opened (available=%d)\n", (Int)s_availableAtOpen);
}

// AIO HUB PSM v5: the floating "AIO Cheat" button, top-right, from the shell through every
// game mode. Called every frame from GameClient::update; found by id each time, so a layout
// teardown that destroys it just means it is recreated next frame. Hidden while the panel is
// open (closing the panel brings the icon back) and while a movie plays.
void EnsureFloatingCheatButton()
{
	if (!TheWindowManager || !TheDisplay || !TheNameKeyGenerator)
		return;
	++s_frameTick;
	// A drag released off the icon never sends GBM_SELECTED; forget it shortly after the
	// last drag movement so the next plain tap still opens the panel.
	if (s_dragMoved && s_frameTick - s_lastDragTick > 20)
	{
		s_dragging = FALSE;
		s_dragMoved = FALSE;
	}
	const NameKeyType id = TheNameKeyGenerator->nameToKey("AIOCheatFloatingButton");
	GameWindow *root = TheWindowManager->winGetWindowFromId(nullptr, id);
	const Bool show = !s_popup && !TheDisplay->isMoviePlaying();
	if (!root)
	{
		if (!show)
			return;
		const Int width = TheDisplay->getWidth(), height = TheDisplay->getHeight();
		const Int w = width * 124 / 800, h = height * 38 / 600;
		Int x = width - w - width * 12 / 800, y = height * 12 / 600;
		if (s_floatPermilleX >= 0 && s_floatPermilleY >= 0)
		{
			x = s_floatPermilleX * width / 1000;
			y = s_floatPermilleY * height / 1000;
			if (x > width - w) x = width - w;
			if (y > height - h) y = height - h;
			if (x < 0) x = 0;
			if (y < 0) y = 0;
		}
		WinInstanceData inst;
		inst.init();
		inst.m_style = GWS_USER_WINDOW;
		root = TheWindowManager->winCreate(nullptr, WIN_STATUS_ENABLED, x, y, w, h, floatSystem, &inst);
		if (!root)
			return;
		root->winSetWindowId(id);
		root->winSetDrawFunc(floatContainerDraw);
		WinInstanceData buttonInst;
		buttonInst.init();
		buttonInst.m_style = GWS_PUSH_BUTTON | GWS_MOUSE_TRACK;
		GameWindow *button = TheWindowManager->gogoGadgetPushButton(root, WIN_STATUS_ENABLED, 0, 0, w, h,
			&buttonInst, cheatFont(), FALSE);
		if (button)
			button->winSetDrawFunc(floatDraw);
		fprintf(stderr, "[GX-CHEAT] floating button created\n");
	}
	root->winHide(!show);
	if (show)
		root->winBringToTop();
}
