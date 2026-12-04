/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/GSCREEN.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : GSCREEN.CPP                                                  *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : January 19, 1995 [JLB]                                       *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   GScreenClass::Add_A_Button -- Add a gadget to the game input system.                      *
 *   GScreenClass::Blit_Display -- Redraw the display from the hidpage to the seenpage.        *
 *   GScreenClass::Flag_To_Redraw -- Flags the display to be redrawn.                          *
 *   GScreenClass::GScreenClass -- Default constructor for GScreenClass.                       *
 *   GScreenClass::Init -- Init's the entire display hierarchy by calling all Init routines.   *
 *   GScreenClass::Init_Clear -- Sets the map to a known state.                                *
 *   GScreenClass::Init_IO -- Initializes the Button list ('Buttons').                         *
 *   GScreenClass::Init_Theater -- Performs theater-specific initializations.                  *
 *   GScreenClass::Input -- Fetches input and processes gadgets.                               *
 *   GScreenClass::One_Time -- Handles one time class setups.                                  *
 *   GScreenClass::Remove_A_Button -- Removes a gadget from the game input system.             *
 *   GScreenClass::Render -- General drawing dispatcher an display update function.            *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "gscreen.h"
#ifdef __ANDROID__
#include "android_video.h"
#include "android_controls.h"
#include "android_shortcuts.h"
#include "_convert.h"
#include "dialog.h"
#include "draw.h"
#include "font.h"
#include "scheme.h"
#include "shapeset.h"
#include "sidebar.h"
#include "techno.h"
#include "house.h"
#include <array>
#include <optional>
#include "globals.h"
#include "win.h"
#include "movies.h"
#include "special.hh"
#include "scenario.h"
#endif

#include "_alpha.h"
#include "_bench.h"
#include "_keyboar.h"
#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "dsurface.h"
#include "_tactica.h"
#include "_tooltip.h"
#include "_xmouse.h"
#include "bench.h"
#include "cctooltip.h"
#include "gadget.h"
#include "goptions.h"
#include "keyboard.h"
#include "savestream.h"
#include "session.h"
#include "surface.h"
#include "tactical.h"
#include "video.h"
#include "zbuffer.h"

#include "bench.hh"
#ifdef __ANDROID__
#include "android_options.h"
#endif

#include <algorithm>

#ifdef __ANDROID__
namespace {
void Draw_Shortcut_Panel(touch_shortcuts::Layout const & layout)
{
	using namespace touch_shortcuts;
	auto & surface = *VisibleSurface;
	Rect const frame(layout.x - Rim, layout.panel_top(), 2 * Step + Size + 2 * Rim, layout.panel_height());
	surface.Fill_Rect(frame, DSurface::Build_Hicolor_Pixel(13, 19, 13));

	auto const * art = SidebarClass::SidebarMiddleShape;
	std::optional<DSurface> sample;
	if (art && SidebarDrawer && art->Get_Width() >= SidebarClass::SIDE_WIDTH && art->Get_Height() >= Size) {
		sample.emplace(art->Get_Width(), art->Get_Height());
		if (sample->Get_Buffer()) {
			sample->Fill(DSurface::Build_Hicolor_Pixel(13, 19, 13));
			Draw_Shape(*sample, *SidebarDrawer, art, 0, Point2D(0, 0), sample->Get_Rect(), SHAPE_WIN_REL);
			surface.Blit_From(Rect(frame.X, frame.Y, frame.Width, Rim), *sample, Rect(0, 0, frame.Width, Rim));
			surface.Blit_From(Rect(frame.X, frame.Y + frame.Height - Rim, frame.Width, Rim), *sample,
				Rect(0, sample->Get_Height() - Rim, frame.Width, Rim));
			for (int y = 0; y < frame.Height; y += sample->Get_Height()) {
				int const height = std::min(sample->Get_Height(), frame.Height - y);
				surface.Blit_From(Rect(frame.X, frame.Y + y, Rim, height), *sample, Rect(0, 0, Rim, height));
				surface.Blit_From(Rect(frame.X + frame.Width - Rim, frame.Y + y, Rim, height), *sample,
					Rect(SidebarClass::SIDE_WIDTH - Rim, 0, Rim, height));
			}
		} else {
			sample.reset();
		}
	}

	std::array<bool, 9> assigned{};
	if (layout.expanded) {
		for (int i = 0; i < Technos.Count(); ++i) {
			auto const * unit = Technos[i];
			if (unit && !unit->IsInLimbo && unit->House && unit->House->Is_Player_Control() &&
				unit->Group >= 0 && unit->Group < int(assigned.size())) {
				assigned[unit->Group] = true;
			}
		}
	}
	for (int id = layout.expanded ? 1 : Groups; id <= Base; ++id) {
		Rect const slot(layout.left(id), layout.top(id), layout.width(id), Size);
		if (sample) {
			// Sample only the centre of a production cell, away from its dividers.
			constexpr int cellInterior = 56;
			for (int offset = 0; offset < slot.Width; offset += cellInterior) {
				int const width = std::min(cellInterior, slot.Width - offset);
				surface.Blit_From(Rect(slot.X + offset, slot.Y, width, Size), *sample,
					Rect(SidebarClass::COLUMN_ONE_X + 5, 0, width, Size));
			}
		}
		surface.Draw_Rect(slot, DSurface::Build_Hicolor_Pixel(114, 115, 95));
		bool const occupied = id < Groups && assigned[id - 1];
		if (occupied) {
			surface.Fill_Rect(Rect(slot.X + 4, slot.Y + 4, 3, 3), DSurface::Build_Hicolor_Pixel(139, 218, 78));
		}
		std::string const label = id == Groups ? (layout.expanded ? "Groups -" : "Groups +") :
			id == Base ? "Base" : std::to_string(id);
		auto * scheme = Fetch_Scheme_By_Name(occupied ? "Green" : DEFAULT_GADGET_SCHEME);
		if (!scheme || !scheme->Converter) continue;
		Simple_Text_Print(label.c_str(), surface, slot,
			Point2D(slot.Width / 2, (slot.Height - Font_From_TPF(TPF_BUTTON)->Get_Height()) / 2),
			scheme, TBLACK, TPF_BUTTON, PURPLE);
	}
}
}
#endif

void Multiplayer_Debug_Print(void);

GadgetClass * GScreenClass::Buttons = NULL;


/***********************************************************************************************
 * GScreenClass::GScreenClass -- Default constructor for GScreenClass.                         *
 *                                                                                             *
 *    This constructor merely sets the display system, so that it will redraw the first time   *
 *    the render function is called.                                                           *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
GScreenClass::GScreenClass(void) :
	ScreenX(0),
	ScreenY(0),
	DrawFlags(GS_REDRAW_ALL)
{
}


/// <summary>
/// Lists the members the game screen holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void GScreenClass::Serialize(SaveStreamClass & stream)
{
	// Buttons -- the input button list, rebuilt from scratch by Init_IO.
	stream.Serialize(ScreenX);
	stream.Serialize(ScreenY);
	// DrawFlags -- a redraw request covers a single frame, and the load asks for a full one.
}


/***********************************************************************************************
 * GScreenClass::One_Time -- Handles one time class setups.                                    *
 *                                                                                             *
 * This routine (and all those that overload it) must perform truly one-time initialization.   *
 * Such init's would normally be done in the constructor, but other aspects of the game may    *
 * not have been initialized at the time the constructors are called (such as the file system, *
 * the display, or other WWLIB subsystems), so many initializations should be deferred to the  *
 * One_Time init's.                                                                            *
 *                                                                                             *
 * Any variables set in this routine should be declared as static, so they won't be modified   *
 * by the load/save process.  Non-static variables will be over-written by a loaded game.      *
 *                                                                                             *
 * This function allocates the shadow buffer that is used for quick screen updates. If         *
 * there were any data files to load, they would be loaded at this time as well.               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Call this routine only ONCE at the beginning of the game.                       *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::One_Time(void)
{
	Buttons = 0;
}


/***********************************************************************************************
 * GScreenClass::Init -- Init's the entire display hierarchy by calling all Init routines.     *
 *                                                                                             *
 * This routine shouldn't be overloaded.  It's the main map initialization routine, and will   *
 * perform a complete map initialization, from mixfiles to clearing the buffers.  Calling this *
 * routine results in calling every initialization routine in the entire map hierarchy.        *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      theater      theater to initialize to                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/28/1994 BR : Created.                                                                  *
 *=============================================================================================*/
void GScreenClass::Init(TheaterType theater)
{
	Init_Clear();
	Init_IO();
}


/***********************************************************************************************
 * GScreenClass::Init_Clear -- Sets the map to a known state.                                  *
 *                                                                                             *
 * This routine (and those that overload it) clears any buffers and variables to a known       *
 * state.  It assumes that all buffers are allocated & valid.  The map should be displayable   *
 * after calling this function, and should draw basically an empty display.                    *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/28/1994 BR : Created.                                                                  *
 *=============================================================================================*/
void GScreenClass::Init_Clear(void)
{
	DrawFlags = GS_REDRAW_ALL;
}


/***********************************************************************************************
 * GScreenClass::Init_IO -- Initializes the Button list ('Buttons').                           *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      none.                                                                                  *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/28/1994 BR : Created.                                                                  *
 *=============================================================================================*/
void GScreenClass::Init_IO(void)
{
	/*
	**	Reset the button list.  This means that any other elements of the map that need
	**	buttons must attach them after this routine is called!
	*/
	Buttons = 0;
}


/***********************************************************************************************
 * GScreenClass::Flag_To_Redraw -- Flags the display to be redrawn.                            *
 *                                                                                             *
 *    This function is used to flag the display system whether any rendering is needed. The    *
 *    parameter tells the system either to redraw EVERYTHING, or just that something somewhere *
 *    has changed and the individual Draw_It functions must be called. When a sub system       *
 *    determines that it needs to render something local to itself, it would call this routine *
 *    with a false parameter. If the entire screen gets trashed or needs to be rebuilt, then   *
 *    this routine will be called with a true parameter.                                       *
 *                                                                                             *
 * INPUT:   complete -- bool; Should the ENTIRE screen be redrawn?                             *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This doesn't actually draw the screen, it merely sets flags so that when the    *
 *             Render() function is called, the appropriate drawing steps will be performed.   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::Flag_To_Redraw(GScreenRedrawFlags flags)
{
	if (TacticalMap != NULL) {
		TacticalMap->IsToRedraw = true;
	}

	if (flags != GS_REDRAW_DIRTY) {
		if (DrawFlags != GS_REDRAW_ALL) {
			DrawFlags = flags;
		}
		Map.Increment_Redraw_Counter();
	}
}


/***********************************************************************************************
 * GScreenClass::Input -- Fetches input and processes gadgets.                                 *
 *                                                                                             *
 *    This routine will fetch the keyboard/mouse input and dispatch this through the gadget    *
 *    system.                                                                                  *
 *                                                                                             *
 * INPUT:   key      -- Reference to the key code (for future examination).                    *
 *                                                                                             *
 *          x,y      -- Reference to mouse coordinates (for future examination).               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::Input(KeyNumType & key, int & x, int & y)
{
	x = Get_Mouse_X();
	y = Get_Mouse_Y();

	if (Buttons != NULL) {

		/*
		**	If any buttons need redrawing, they will do so in the Input routine, and
		**	they should draw themselves to the HidPage.  So, flag ourselves for a Blit
		**	to show the newly drawn buttons.
		*/
		if (Buttons->Is_List_To_Redraw()) {
			Flag_To_Redraw();
		}

		Surface * oldpage = LogicalSurface;
		LogicalSurface = HiddenSurface;

		key = Buttons->Input();

		LogicalSurface = oldpage;

	} else {
		key = Keyboard->Check();

		if (key != 0) {
			key = Keyboard->Get();
		}
	}

	AI(key, Point2D(x, y));
}


/***********************************************************************************************
 * GScreenClass::Add_A_Button -- Add a gadget to the game input system.                        *
 *                                                                                             *
 *    This will add a gadget to the game input system. The gadget will be processed in         *
 *    subsequent calls to the GScreenClass::Input() function.                                  *
 *                                                                                             *
 * INPUT:   gadget   -- Reference to the gadget that will be added to the input system.        *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::Add_A_Button(GadgetClass & gadget)
{
	/*
	**	If this gadget is already in the list, remove it before adding it in:
	**	- If 1st gadget in list, use Remove_A_Button to remove it, to reset the
	**	value of 'Buttons' appropriately
	**	- Otherwise, just call the Remove function for that gadget to remove it
	**	from any list it may be in
	*/
	if (Buttons == &gadget) {
		Remove_A_Button(gadget);
	} else {
		gadget.Remove();
	}

	/*
	**	Now add the gadget to our list:
	**	- If there are not buttons, start the list with this one
	**	- Otherwise, add it to the tail of the existing list
	*/
	if (Buttons) {
		gadget.Add_Tail(*Buttons);
	} else {
		Buttons = &gadget;
	}
}


/***********************************************************************************************
 * GScreenClass::Remove_A_Button -- Removes a gadget from the game input system.               *
 *                                                                                             *
 * INPUT:   gadget   -- Reference to the gadget that will be removed from the input system.    *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   'gadget' MUST be already a part of 'Buttons', or the new value of 'Buttons'     *
 *               will be invalid!                                                              *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   01/19/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::Remove_A_Button(GadgetClass & gadget)
{
	Buttons = (GadgetClass *)gadget.Remove();
}


/***********************************************************************************************
 * GScreenClass::Render -- General drawing dispatcher an display update function.              *
 *                                                                                             *
 *    This routine should be called in the main game loop (once every game frame). It will     *
 *    call the Draw_It() function if necessary. All rendering is performed to the LogicPage    *
 *    which is set to the HIDPAGE. After rendering has been performed, the HIDPAGE is          *
 *    copied to the visible page.                                                              *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   This actually updates the graphic display. As a result it can take quite a      *
 *             while to perform.                                                               *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/15/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void GScreenClass::Render(void)
{
#ifdef __ANDROID__
	if (VisibleSurface == nullptr || CompositeSurface == nullptr || TacticalMap == nullptr || DepthBuffer == nullptr || AlphaBuffer == nullptr) {
		return;
	}
#endif

	BStart(BENCH_GSCREEN_RENDER);

	Surface * oldpage = LogicalSurface;
	LogicalSurface = CompositeSurface;

	bool redraw = DrawFlags != GS_REDRAW_DIRTY;
	bool complete = DrawFlags == GS_REDRAW_ALL;

	TacticalMap->Render(*CompositeSurface, redraw, DRAW_PASS_PAN);
	TacticalMap->Render(*CompositeSurface, redraw, DRAW_PASS_BACKGROUND);
        Draw_It(complete);
	TacticalMap->Render(*CompositeSurface, redraw, DRAW_PASS_FOREGROUND);
	#ifndef __ANDROID__
	if (Buttons) Buttons->Draw_All(false);
	#endif

#ifdef _DEBUG
	/*
	**	Draw the Editor's buttons
	*/
	if (Debug_Map) {
		if (Buttons) {
			Buttons->Draw_All();
		}
	}
#endif
	/*
	**	Draw the multiplayer message system to the Hidpage at this point.
	**	This way, they'll Blit along with the rest of the map.
	*/
#ifndef __ANDROID__
	Session.Messages.Draw();
#endif
#ifndef __ANDROID__
        if (Session.ShowInternetDebug) {
		Multiplayer_Debug_Print();
	}

	if (ToolTips != NULL) {
		ToolTips->Draw_Current();
	}
	#endif

	Blit_Display();
	DrawFlags = GS_REDRAW_DIRTY;

	BEnd(BENCH_GSCREEN_RENDER);
	LogicalSurface = oldpage;
}


/***********************************************************************************************
 * GScreenClass::Blit_Display -- Redraw the display from the hidpage to the seenpage.          *
 *                                                                                             *
 *    This routine is used to copy the correct display from the HIDPAGE                        *
 *    to the SEENPAGE.                                                                         *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   02/14/1994 JLB : Created.                                                                 *
 *   05/01/1994 JLB : Converted to member function.                                            *
 *=============================================================================================*/
void GScreenClass::Blit_Display(void)
{
	BStart(BENCH_BLIT_DISPLAY);
	Update_Visible_Surface(CompositeSurface, NULL);
	BEnd(BENCH_BLIT_DISPLAY);
}


/// <summary>
/// Repaints the dialog controls that the last frame drew over.
/// The dialogs are ordinary child windows that paint themselves onto the game's own
/// surfaces, so a frame put on top of them takes their pixels with it. Windows is asked
/// to repaint them straight away, and the controls are grandchildren of the main window
/// rather than children, so the whole subtree has to be included.
/// </summary>
void Heal_Dialog_Controls(void)
{
	if (_dialog_count <= 0 || MainWindow == NULL) {
		return;
	}

	for (HWND child = GetWindow(MainWindow, GW_CHILD); child != NULL; child = GetWindow(child, GW_HWNDNEXT)) {
		if (IsWindowVisible(child)) {
			RedrawWindow(child, NULL, NULL, RDW_INVALIDATE|RDW_UPDATENOW|RDW_ERASE|RDW_ALLCHILDREN);
		}
	}
}


/// <summary>
/// Presents a rendered surface onto the visible surface.
/// This is the low level routine that gets a finished frame in front of the player. The
/// destination is the visible surface, adjusted for the screen shake and for a sidebar
/// sitting on the left, and the source is narrowed when the tactical map is zoomed. Any
/// strip that the shake has left uncovered is filled with black.
/// </summary>
/// <param name="surface">The surface holding the frame to present.</param>
/// <param name="rect">The portion of the surface to present, or NULL for all of it.</param>
void Update_Visible_Surface(Surface *surface, Rect *rect)
{
	Rect fill_rect;

	if (rect == NULL) {
		fill_rect = surface->Get_Rect();
		rect = &fill_rect;
	}

	Rect dest_rect(0, 0, surface->Get_Width(), surface->Get_Height());

	/// Screen shake handling
	if (Map.ScreenX == 0 && Map.ScreenY == 0) {
		// Do nothing
	} else {
		if (Map.ScreenX > 0) {
			dest_rect.X += Map.ScreenX;
			dest_rect.Width -= Map.ScreenX;
		} else if (Map.ScreenX < 0) {
			dest_rect.Width += Map.ScreenX;
		}
		if (Map.ScreenY > 0) {
			dest_rect.Y += Map.ScreenY;
			dest_rect.Height -= Map.ScreenY;
		} else if (Map.ScreenY < 0) {
			dest_rect.Height += Map.ScreenY;
		}
	}

	/// Adjust for sidebar position
	if (!Options.IsSidebarOnRight && !Debug_Map) {
		dest_rect.X += std::max(std::min(SidebarSurface->Get_Width(), VisibleRect.Width - dest_rect.Width), 0);
	}

	/*
	 * Copy input rect to source rect
	 */
	Rect src_rect = *rect;

	/// Apply zoom factor if tactical map is zoomed
	if (TacticalMap && (TacticalMap->ZoomFactor != 1.0)) {

		/*
		 * Compute zoomed source rect centered
		 */
		int zoom_surface_width = surface->Get_Width();
		int zoom_surface_height = surface->Get_Height();

		Rect tmp;
		double zoomed_width = (double)zoom_surface_width / TacticalMap->ZoomFactor;
		tmp.X = (int)(((double)zoom_surface_width - zoomed_width) / 2.0);
		double zoomed_height = (double)zoom_surface_height / TacticalMap->ZoomFactor;
		tmp.Y = (int)(((double)zoom_surface_height - zoomed_height) / 2.0);
		tmp.Width = (int)zoomed_width;
		tmp.Height = (int)zoomed_height;

		src_rect = tmp;

	} else {

		if (src_rect.Width >= dest_rect.Width) {
			src_rect.Width = dest_rect.Width;
		}
		if (src_rect.Height >= dest_rect.Height) {
			src_rect.Height = dest_rect.Height;
		}

	}

	if (Map.ScreenY < 0) {
		src_rect.Y -= Map.ScreenY;
	}

	if (Map.ScreenX < 0) {
		src_rect.X -= Map.ScreenX;
	}

	/// Draw filler for X offset
	if (Map.ScreenX != 0) {
		fill_rect.Set(fill_rect.X, 0, abs(Map.ScreenX), surface->Get_Height());
		fill_rect.X = Map.ScreenX < 0 ? dest_rect.X + dest_rect.Width : dest_rect.X - Map.ScreenX;

		VisibleSurface->Fill_Rect(VisibleSurface->Get_Rect(), fill_rect, 0);
	}

	/// Draw filler for Y offset
	if (Map.ScreenY != 0) {
		fill_rect.Set(0, fill_rect.Y, surface->Get_Width(), abs(Map.ScreenY));
		fill_rect.Y = Map.ScreenY < 0 ? dest_rect.Y + dest_rect.Height : dest_rect.Y - Map.ScreenY;

		VisibleSurface->Fill_Rect(VisibleSurface->Get_Rect(), fill_rect, 0);
	}

	/*
	 * Now blit the source surface to the visible surface
	 */
	VisibleSurface->Blit_From(dest_rect, *surface, src_rect, false, true);

#ifdef __ANDROID__
	if (surface == CompositeSurface && ScenarioActive) {
		Android_Video_Zoom_Battlefield(VisibleSurface);
		Surface * const previous = LogicalSurface;
		LogicalSurface = VisibleSurface;
		Session.Messages.Draw();
		using namespace touch_shortcuts;
		int placement = AndroidControls.ShortcutPlacement.load();
		bool show = placement && _dialog_count == 0 && GameInFocus && !Session.Play && !Session.Messages.Is_Edit() &&
			SpecialDialog == SDLG_NONE && !(Scen && Scen->IsInputLocked) && !AndroidMenuActive.load() && !Movie_Is_Playing();
		int left = Options.IsSidebarOnRight ? TacticalRect.X : SidebarRect.Width;
		bool bottom = placement == 1;
		int const panel_width = 2 * Step + Size + 2 * Rim;
		int const x = Options.IsSidebarOnRight ? left + TacticalRect.Width - panel_width + Rim : left + Rim;
		auto layout = panel.frame(show, x,
			bottom ? TacticalRect.Y + TacticalRect.Height - Size - 8 : TacticalRect.Y + 8,
			bottom ? -1 : 1);
		if (show) Draw_Shortcut_Panel(layout);
		int chatX;
		if (_dialog_count == 0 && GameInFocus && Android_Match_Chat_Button(chatX)) {
			Rect const button(chatX, 0, 64, 16);
			VisibleSurface->Fill_Rect(button, DSurface::Build_Hicolor_Pixel(20, 25, 19));
			VisibleSurface->Draw_Rect(button, DSurface::Build_Hicolor_Pixel(114, 115, 95));
			auto * scheme = Fetch_Scheme_By_Name(DEFAULT_GADGET_SCHEME);
			if (scheme && scheme->Converter)
				Simple_Text_Print("Chat", *VisibleSurface, button, Point2D(32, 2),
					scheme, TBLACK, TPF_BUTTON, PURPLE);
		}
		LogicalSurface = previous;
	}
#endif
	Heal_Dialog_Controls();
#ifdef __ANDROID__
	DSurface * visible = static_cast<DSurface *>(VisibleSurface);
	Android_Video_Present(visible->Get_Buffer(), visible->Get_Width(), visible->Get_Height(), visible->Stride(), surface == CompositeSurface && ScenarioActive);
#else
	Video_Present_If_Dirty();
#endif
}


/// <summary>
/// Performs the per frame logic for the game screen.
/// This routine eases the screen shake offset back toward its resting position, so that a
/// jolt requested by an explosion or a superweapon settles down of its own accord. Derived
/// screens call this routine from their own logic pass.
/// </summary>
/// <param name="xy">The current mouse position.</param>
void GScreenClass::AI(KeyNumType &, Point2D const & xy)
{
	ScreenX < 0 ? ScreenX += 1 : ScreenX > 0 ? ScreenX -= 1 : 0;
	ScreenY < 0 ? ScreenY += 1 : ScreenY > 0 ? ScreenY -= 1 : 0;
}
