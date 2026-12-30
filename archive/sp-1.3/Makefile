# CoD2SP_s.exe (the 1.2 build that patch 1.3 also ships), built with Visual C++ .NET 2003 (cl 13.10.3077, /GL + link /LTCG).
#
#   make release    build/release/CoD2SP_s.exe (the retail link: fixed image, PDB record)
#   make check      release + compare with the SHA-256 in checksums.yml
#   make gfx-release / gfx-check    the same for the renderer DLL (gfx.mk)
#   make check-all  both binaries

IMAGE  := cod2-msvc71-vs2003-ft
REL    := build/release/CoD2SP_s.exe
# your own copy of the retail exe; only its icon is read
ANCHOR ?= CoD2SP_s.exe
JOBS   ?= $(shell nproc)
# the exe as the linker wrote it, before the disc copy protection was added
SHA256 := e79ee9d9dcfef65a8f2a22552d4e688e9652bebae275de93ffe6410bb6ddbb71
# retail CodeView PDB GUID in exe byte order; guidpin.c feeds it to UuidCreate
PDB_GUID := 8d130e96fd4efe49855f2adc3e9051f6
# retail Direct3DCreate9 import hint is 9 = Summer/Oct 2004 d3d9.lib (dec2004 gives 10)
DXSDK  ?= sdk/sum2004

ifndef IN_IMAGE

release:
	@mkdir -p build/lib && python3 tools/rsrc.py $(ANCHOR) build/cod2sp.ico
	@cp -p $(DXSDK)/Lib/d3d9.lib build/lib/d3d9.lib
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -v $(CURDIR)/src:/builds/pc_1.3_1_1/pc/cod2src -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$(JOBS) IN_IMAGE=1 $(REL); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'
	@sha256sum $(REL)

check: release
	echo "$(SHA256)  $(REL)" | sha256sum -c -

gfx-release gfx-check:
	$(MAKE) -f gfx.mk $(@:gfx-%=%) DXSDK=$(abspath $(DXSDK)) JOBS=$(JOBS)

check-all: check
	$(MAKE) gfx-check

clean:
	rm -rf build

.PHONY: release check gfx-release gfx-check check-all clean

else

# Link order = retail order: under /LTCG it decides where every function and variable lands.
SRCS := \
	universal/assertive.cpp \
	qcommon/buildnumber.c \
	client/cl_cgame.cpp \
	client/cl_cin.cpp \
	client/cl_console.cpp \
	client/cl_demo.cpp \
	client/cl_devgui.cpp \
	client/cl_input.cpp \
	client/cl_keys.cpp \
	client/cl_main.cpp \
	client/cl_parse.cpp \
	client/cl_scrn.cpp \
	client/cl_ui.cpp \
	qcommon/cm_load.cpp \
	qcommon/cm_load_obj.cpp \
	qcommon/cm_mesh.cpp \
	qcommon/cm_polylib.cpp \
	qcommon/cm_staticmodel.cpp \
	qcommon/cm_staticmodel_load_obj.cpp \
	qcommon/cm_test.cpp \
	qcommon/cm_trace.cpp \
	qcommon/cm_tracebox.cpp \
	qcommon/cm_world.cpp \
	qcommon/cmd.cpp \
	qcommon/com_bsp_load_obj.cpp \
	qcommon/com_fileaccess.cpp \
	universal/com_files.cpp \
	universal/com_math.cpp \
	universal/com_memory.cpp \
	qcommon/com_playerprofile.cpp \
	qcommon/com_profilemapload.cpp \
	universal/com_shared.cpp \
	universal/com_sndalias.cpp \
	universal/com_sndalias_load_obj.cpp \
	qcommon/common.cpp \
	qcommon/dobj_management.cpp \
	devgui/devgui.cpp \
	devgui/devgui_input.cpp \
	devgui/devgui_util.cpp \
	universal/dvar.cpp \
	qcommon/dvar_cmds.cpp \
	qcommon/files.cpp \
	botlib/l_memory.cpp \
	botlib/l_precomp.cpp \
	botlib/l_script.cpp \
	qcommon/legacyhacks.cpp \
	qcommon/md4.cpp \
	qcommon/mem_track.cpp \
	universal/memfile.cpp \
	qcommon/msg.cpp \
	universal/q_parse.cpp \
	universal/q_shared.cpp \
	client/screen_placement.cpp \
	snd.cpp \
	snd_utils.cpp \
	qcommon/statmonitor.cpp \
	universal/surfaceflags.cpp \
	server/sv_ccmds.cpp \
	server/sv_client.cpp \
	server/sv_demo.cpp \
	server/sv_game.cpp \
	server/sv_init.cpp \
	server/sv_main.cpp \
	server/sv_snapshot.cpp \
	server/sv_world.cpp \
	qcommon/threads.cpp \
	ui/ui_component.cpp \
	win32/win_common.cpp \
	win32/win_configure.cpp \
	win32/win_input.cpp \
	win32/win_localize.cpp \
	win32/win_main.cpp \
	win32/win_net.cpp \
	win32/win_shared.cpp \
	win32/win_splash.cpp \
	win32/win_syscon.cpp \
	win32/win_wndproc.cpp \
	script/scr_animtree.cpp \
	script/scr_compiler.cpp \
	script/scr_debugger.cpp \
	script/scr_evaluate.cpp \
	script/scr_main.cpp \
	script/scr_memorytree.cpp \
	script/scr_parser.cpp \
	script/scr_parsetree.cpp \
	script/scr_readwrite.cpp \
	script/scr_stringlist.cpp \
	script/scr_tempmemory.cpp \
	script/scr_variable.cpp \
	script/scr_vm.cpp \
	script/scr_yacc.c \
	xanim/dobj.cpp \
	xanim/xanim.cpp \
	xanim/xanim_load_obj.cpp \
	xanim/xanim_readwrite.cpp \
	xanim/xmodel.cpp \
	xanim/xmodel_load_obj.cpp \
	xanim/xmodel_utils.cpp \
	EffectsCore/FxArchive.cpp \
	EffectsCore/FxChannel.cpp \
	EffectsCore/FxCurve.cpp \
	EffectsCore/FxCurve_load_obj.cpp \
	EffectsCore/fx_dvars.cpp \
	EffectsCore/Fxexport.cpp \
	EffectsCore/FxMemMgr.cpp \
	EffectsCore/FxPrimitives.cpp \
	EffectsCore/FxProfile.cpp \
	EffectsCore/FxScheduler.cpp \
	EffectsCore/FxScheduler_load_obj.cpp \
	EffectsCore/FxSystem.cpp \
	EffectsCore/FxTemplate.cpp \
	EffectsCore/FxUtil.cpp \
	EffectsCore/GenericParser2.cpp \
	zlib/adler32.c \
	zlib/compress.c \
	zlib/deflate.c \
	zlib/infblock.c \
	zlib/infcodes.c \
	zlib/inffast.c \
	zlib/inflate.c \
	zlib/inftrees.c \
	zlib/infutil.c \
	zlib/trees.c \
	zlib/uncompr.c \
	zlib/unzip.c \
	zlib/zutil.c \
	stringed/stringed_hooks.cpp \
	stringed/stringed_ingame.cpp \
	stringed/stringed_interface.cpp \
	win32/cinematics.cpp \
	win32/snd_driver.cpp \
	unknown/sp_empty_21.cpp \
	cgame/cg_main.cpp \
	cgame/cg_snapshot.cpp \
	cgame/cg_consolecmds.cpp \
	cgame/cg_servercmds.cpp \
	cgame/cg_newDraw.cpp \
	cgame/cg_ents.cpp \
	cgame/cg_marks.cpp \
	cgame/cg_view.cpp \
	cgame/cg_modelpreviewer.cpp \
	cgame/cg_drawtools.cpp \
	cgame/cg_shellshock.cpp \
	cgame/cg_weapons.cpp \
	cgame/offhandweapons.cpp \
	cgame/cg_effects_load_obj.cpp \
	cgame/cg_info.cpp \
	cgame/cg_predict.cpp \
	cgame/cg_playerstate.cpp \
	cgame/cg_event.cpp \
	cgame/cg_draw.cpp \
	cgame/cg_scoreboard.cpp \
	cgame/cg_localents.cpp \
	cgame/cg_compassfriendlies.cpp \
	cgame/cg_actors.cpp \
	cgame/cg_hudelem.cpp \
	cgame/cg_mem_track.cpp \
	cgame/cg_devgui.cpp \
	ui/ui_main.cpp \
	ui/ui_shared.cpp \
	ui/mission.cpp \
	ui/ui_shared_obj.cpp \
	ui/ui_utils.cpp \
	ui/ui_atoms.cpp \
	ui/ui_mem_track.cpp \
	game/savememory.cpp \
	game/g_utils.cpp \
	game/g_main.cpp \
	bgame/bg_weapons.cpp \
	game/savedevice_pc.cpp \
	game/g_save.cpp \
	game/g_active.cpp \
	game/g_client.cpp \
	game/g_cmds.cpp \
	game/g_svcmds.cpp \
	game/g_scr_main.cpp \
	game/g_spawn.cpp \
	bgame/bg_misc.cpp \
	game/actor.cpp \
	game/scr_const.cpp \
	bgame/bg_misctables.cpp \
	bgame/bg_weapons_load_obj.cpp \
	bgame/bg_pmove.cpp \
	game/g_scr_vehicle.cpp \
	bgame/bg_actor_prone.cpp \
	game/ai_history.cpp \
	game/g_actor_prone.cpp \
	game/sentient.cpp \
	game/pathnode.cpp \
	game/turret.cpp \
	game/actor_grenade.cpp \
	game/g_items.cpp \
	game/actor_badplace.cpp \
	game/g_scr_load_obj.cpp \
	bgame/bg_mantle.cpp \
	game/g_missile.cpp \
	game/g_combat.cpp \
	game/g_trigger.cpp \
	universal/g_vehicle_path.cpp \
	game/g_debug.cpp \
	game/g_mover.cpp \
	game/pathnode_load_obj.cpp \
	game/g_misc.cpp \
	game/g_hudelem.cpp \
	game/mission_dvarlist.cpp \
	game/g_weapon.cpp \
	game/actor_spawner.cpp \
	game/g_scr_mover.cpp \
	game/player_use.cpp \
	game/actor_events.cpp \
	game/g_load_utils.cpp \
	game/actor_fields.cpp \
	game/g_client_script_cmd.cpp \
	game/actor_animapi.cpp \
	game/g_animscripted.cpp \
	game/sentient_script_cmd.cpp \
	game/actor_script_cmd.cpp \
	game/g_client_fields.cpp \
	game/sentient_fields.cpp \
	bgame/bg_jump.cpp \
	game/actor_navigation.cpp \
	game/actor_physics.cpp \
	game/actor_death.cpp \
	game/actor_exposed.cpp \
	game/actor_generic.cpp \
	game/actor_turret.cpp \
	game/actor_animscripted.cpp \
	game/actor_suppression.cpp \
	game/actor_negotiation.cpp \
	game/actor_cover.cpp \
	game/actor_senses.cpp \
	game/actor_pain.cpp \
	game/actor_lookat.cpp \
	game/actor_threat.cpp \
	game/g_weapon_load_obj.cpp \
	bgame/bg_slidemove.cpp \
	game/actor_aim.cpp \
	game/actor_team_move.cpp \
	game/g_mem_track.cpp \
	game/g_devgui.cpp \
	unknown/sp_empty_1.cpp \
	unknown/sp_empty_2.cpp \
	unknown/sp_empty_3.cpp \
	unknown/sp_empty_4.cpp \
	unknown/sp_empty_5.cpp \
	unknown/sp_empty_6.cpp \
	unknown/sp_empty_7.cpp \
	unknown/sp_empty_8.cpp \
	unknown/sp_empty_9.cpp \
	unknown/sp_empty_10.cpp \
	unknown/sp_empty_11.cpp \
	unknown/sp_empty_12.cpp \
	unknown/sp_empty_13.cpp \
	unknown/sp_empty_14.cpp \
	unknown/sp_empty_15.cpp \
	unknown/sp_empty_16.cpp \
	unknown/sp_empty_17.cpp \
	unknown/sp_empty_18.cpp \
	unknown/sp_empty_19.cpp \
	unknown/sp_empty_20.cpp
OBJS   := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

CL     := wine /opt/msvc710/Vc7/bin/cl.exe
LINK   := wine /opt/msvc710/Vc7/bin/link.exe
RC     := wine /opt/msvc710/Vc7/bin/rc.exe
CFLAGS := /nologo /c /O2 /GL /MT /DNDEBUG /DWIN32 /DW32_CLIENT /DCOD2SP /FI.\\compat\\msvc71.h /I.\\compat\\include \
	/I.\\universal /I. /I.\\qcommon /I.\\game /I.\\server /I.\\server_mp /I.\\bgame /I.\\script /I.\\xanim \
	/I.\\stringed
LFLAGS := /nologo /LTCG /SAFESEH:NO /OPT:NOREF /OPT:NOICF /FIXED /SUBSYSTEM:WINDOWS /STACK:0x10000,0x1000 /MAP:build\\release\\CoD2SP_s.map

win = $(subst /,\\,$(1))
# header dependencies from /showIncludes (system headers skipped)
deps = awk '/including file:/{sub(/.*including file: */,""); gsub(/\\/,"/"); if ($$0 ~ /^[zZ]:\/opt/) next; \
	sub(/^[zZ]:\/w\/src\//,"src/"); sub(/^(\.\/)+/,"src/"); while (sub(/\/[^\/.][^\/]*\/\.\.\//,"/")); \
	sub(/\/headers\/pc\//,"/headers/PC/"); sub(/\/headers\/mac\//,"/headers/Mac/"); \
	sub(/\/effectscore\//,"/EffectsCore/"); \
	print "$@: " $$0; print $$0 ":"}' $@.log > $@.d

-include $(OBJS:=.d)

build/obj/%.obj: src/%.cpp
	@mkdir -p $(dir $@); rm -f $@
	@cd src && $(CL) $(CFLAGS) $(TUFLAGS) /showIncludes /Fo..\\$(call win,$@) .\\$(call win,$*.cpp) > ../$@.log 2>&1 || (grep -v including ../$@.log; false)
	@$(deps)

build/obj/%.obj: src/%.c
	@mkdir -p $(dir $@); rm -f $@
	@cd src && $(CL) $(CFLAGS) $(TUFLAGS) /showIncludes /Fo..\\$(call win,$@) .\\$(call win,$*.c) > ../$@.log 2>&1 || (grep -v including ../$@.log; false)
	@$(deps)

LIBS   := winmm.lib wsock32.lib build\\lib\\mss32.lib build\\lib\\d3d9.lib kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib libcmt.lib

# the retail mss32.lib (MSS_auto_cleanup + imports) was built with VS .NET 2002 (7.00.9466), local copy in vc70/ (not in git)
build/lib/mss_auto.obj: src/lib/mss_auto.c
	@mkdir -p $(dir $@)
	@cd src && wine ../vc70/cl.exe /nologo /c /O2 /MT /DNDEBUG /Fo..\\build\\lib\\mss_auto.obj lib\\mss_auto.c > ../$@.log 2>&1 || (cat ../$@.log; false)

# second plain lib pass puts mss_auto.obj before the import descriptor (retail Rich order)
build/lib/mss32.lib: src/lib/mss32.def build/lib/mss_auto.obj src/lib/impname.pl
	@wine vc70/lib.exe /nologo /machine:x86 /def:$(call win,$<) /out:build\\lib\\mss32_imp.lib > $@.log 2>&1 || (cat $@.log; false)
	@perl src/lib/impname.pl build/lib/mss32_imp.lib 1 >> $@.log
	@wine vc70/lib.exe /nologo /out:build\\lib\\mss32_1.lib build\\lib\\mss32_imp.lib build\\lib\\mss_auto.obj >> $@.log 2>&1 || (cat $@.log; false)
	@wine vc70/lib.exe /nologo /out:$(call win,$@) build\\lib\\mss32_1.lib >> $@.log 2>&1 || (cat $@.log; false)

# icon comes from the local retail exe (host step above)
build/cod2sp.res: src/cod2sp.rc build/cod2sp.ico
	@cd src && $(RC) /l 0x409 /fo..\\build\\cod2sp.res cod2sp.rc > ../$@.log 2>&1 || (cat ../$@.log; false)

$(REL): $(OBJS) build/lib/mss32.lib build/cod2sp.res
	@mkdir -p $(dir $@) "$$(winepath -u 'c:\builds\pc_1.3_1_1\pc\cod2\pc')"
	@printf '%s\n' $(call win,$(OBJS)) > build/objs.rsp
	wineserver -k 2>/dev/null; export FAKETIME='2006-03-31 03:37:27' GUIDPIN=$(PDB_GUID) LD_PRELOAD="$(wildcard /usr/lib/*/faketime/libfaketime.so.1) $(CURDIR)/build/guidpin.so"; $(LINK) $(LFLAGS) /DEBUG '/PDB:c:\builds\pc_1.3_1_1\pc\cod2\pc\CoD2SP_s.pdb' /OUT:$(call win,$@) @build\\objs.rsp build\\cod2sp.res $(LIBS) > build/release/link.log 2>&1 || { tail -10 build/release/link.log; exit 1; }
	@cp "$$(winepath -u 'c:\builds\pc_1.3_1_1\pc\cod2\pc\CoD2SP_s.pdb')" build/release/CoD2SP_s.pdb

endif
