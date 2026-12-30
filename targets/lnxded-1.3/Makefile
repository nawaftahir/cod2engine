# Linux dedicated server 1.3 (cod2_lnxded_1_3).
#   make          build build/cod2_lnxded_1_3 inside the toolchain image
#   make check    compare its SHA-256 with checksums.yml
#   make verify   compare every TU with the original (host python3 + binutils)
#   make toolchain  build the toolchain image
#   make clean

IMAGE := cod2engine-linux-breezy-1.3
OUT   := build/cod2_lnxded_1_3

ifndef IN_IMAGE

DOCKER := docker run --rm --platform linux/386 -u $$(id -u):$$(id -g) -v "$(CURDIR)":/work -w /work $(IMAGE)

all:
	@python3 ../../tools/stage.py $(CURDIR)
	$(DOCKER) make -j$$(nproc) IN_IMAGE=1 $(OUT)

check: all
	@test "$$(sha256sum < $(OUT) | cut -c1-64)" = "$$(awk '/sha256:/ {print $$2}' checksums.yml)" \
		&& echo "SHA256 IDENTICAL" || { echo "SHA256 DIFFERS"; exit 1; }

verify: all
	tools/verify.sh

toolchain:
	docker build --platform linux/386 --build-arg LIBC6=2.3.5-1ubuntu12.5.10.1 -t $(IMAGE) ../../toolchains/linux-breezy

clean:
	rm -rf build

.PHONY: all check verify toolchain clean

else

# Link order: it decides where every function and variable lands in the binary.
SRCS := \
	botlib/l_memory.cpp \
	botlib/l_precomp.cpp \
	botlib/l_script.cpp \
	qcommon/buildNumber_mp.c \
	qcommon/com_bsp_load_obj.cpp \
	qcommon/cm_load.cpp \
	qcommon/cm_load_obj.cpp \
	qcommon/cm_mesh.cpp \
	qcommon/cm_polylib.cpp \
	unknown/after_cm_polylib.cpp \
	qcommon/cm_staticmodel.cpp \
	qcommon/cm_staticmodel_load_obj.cpp \
	qcommon/cm_test.cpp \
	qcommon/cm_trace.cpp \
	qcommon/cm_tracebox.cpp \
	qcommon/cm_world.cpp \
	qcommon/cmd.cpp \
	qcommon/com_fileaccess.cpp \
	universal/com_memory_high.cpp \
	qcommon/common.cpp \
	qcommon/dobj_management.cpp \
	unknown/after_dobj_management.cpp \
	qcommon/dvar_cmds.cpp \
	qcommon/files.cpp \
	qcommon/huffman.cpp \
	qcommon/legacyhacks.cpp \
	qcommon/md4.cpp \
	qcommon/msg_mp.cpp \
	unknown/after_msg_mp.cpp \
	qcommon/net_chan_mp.cpp \
	qcommon/statmonitor.cpp \
	script/scr_animtree.cpp \
	script/scr_compiler.cpp \
	script/scr_main.cpp \
	script/scr_memorytree.cpp \
	script/scr_parser.cpp \
	script/scr_parsetree.cpp \
	script/scr_stringlist.cpp \
	script/scr_tempmemory.cpp \
	unknown/after_scr_tempmemory.cpp \
	script/scr_variable.cpp \
	script/scr_vm.cpp \
	unknown/after_scr_vm.cpp \
	script/scr_yacc_linux.c \
	server_mp/sv_ccmds_mp.cpp \
	server_mp/sv_client_mp.cpp \
	server_mp/sv_game_mp.cpp \
	server_mp/sv_init_mp.cpp \
	server_mp/sv_main_mp.cpp \
	server_mp/sv_main_pc_mp.cpp \
	server_mp/sv_net_chan_mp.cpp \
	server_mp/sv_snapshot_mp.cpp \
	server_mp/sv_voice_mp.cpp \
	server_mp/sv_world_mp.cpp \
	universal/assertive.cpp \
	unknown/after_assertive.cpp \
	universal/com_files.cpp \
	unknown/after_com_files.cpp \
	universal/com_math.cpp \
	universal/com_memory.cpp \
	unknown/after_com_memory.cpp \
	universal/com_shared.cpp \
	universal/com_sndalias.cpp \
	universal/com_sndalias_load_obj.cpp \
	unknown/after_com_sndalias_load_obj.cpp \
	universal/dvar.cpp \
	universal/memfile.cpp \
	universal/q_parse.cpp \
	universal/q_shared.cpp \
	universal/surfaceflags.cpp \
	xanim/dobj.cpp \
	xanim/xanim.cpp \
	xanim/xanim_load_obj.cpp \
	xanim/xmodel.cpp \
	xanim/xmodel_load_obj.cpp \
	xanim/xmodel_utils.cpp \
	unknown/after_xmodel_utils.cpp \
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
	unix/unix_dir.c \
	unix/unix_main.cpp \
	unix/unix_net.cpp \
	unix/unix_shared.cpp \
	unix/unix_threads.cpp \
	client/snd_null.cpp \
	unknown/after_snd_null.cpp \
	bgame/bg_animation_mp.cpp \
	bgame/bg_jump.cpp \
	bgame/bg_mantle.cpp \
	bgame/bg_misc.cpp \
	bgame/bg_misctables.cpp \
	bgame/bg_pmove.cpp \
	bgame/bg_slidemove.cpp \
	bgame/bg_weapons.cpp \
	bgame/bg_weapons_load_obj.cpp \
	unknown/after_bg_weapons_load_obj.cpp \
	cgame_mp/cg_predict_mp.cpp \
	game/g_load_utils.cpp \
	unknown/after_g_load_utils.cpp \
	game/g_weapon_load_obj.cpp \
	game_mp/g_active_mp.cpp \
	game_mp/g_client_fields_mp.cpp \
	game_mp/g_client_mp.cpp \
	game_mp/g_client_script_cmd_mp.cpp \
	game_mp/g_cmds_mp.cpp \
	game_mp/g_combat_mp.cpp \
	game/g_debug_mp.cpp \
	game_mp/g_hudelem_mp.cpp \
	game_mp/g_items_mp.cpp \
	game_mp/g_main_mp.cpp \
	game_mp/g_misc_mp.cpp \
	unknown/after_g_misc_mp.cpp \
	game_mp/g_missile_mp.cpp \
	game_mp/g_mover_mp.cpp \
	unknown/after_g_mover_mp.cpp \
	game_mp/g_scr_main_mp.cpp \
	game_mp/g_scr_mover_mp.cpp \
	game_mp/g_spawn_mp.cpp \
	game_mp/g_svcmds_mp.cpp \
	game_mp/g_team_mp.cpp \
	game_mp/g_trigger_mp.cpp \
	game_mp/g_utils_mp.cpp \
	game_mp/g_weapon_mp.cpp \
	game_mp/player_use_mp.cpp \
	game_mp/scr_const_mp.cpp \
	unknown/after_scr_const_mp.cpp \
	EffectsCore/FxArchive.cpp \
	EffectsCore/FxChannel.cpp \
	EffectsCore/FxCurve.cpp \
	EffectsCore/FxCurve_load_obj.cpp \
	EffectsCore/FxMemMgr.cpp \
	EffectsCore/FxPrimitives.cpp \
	EffectsCore/FxScheduler.cpp \
	EffectsCore/FxScheduler_load_obj.cpp \
	EffectsCore/FxSystem.cpp \
	EffectsCore/FxTemplate.cpp \
	EffectsCore/Fxexport.cpp \
	EffectsCore/GenericParser2.cpp \
	unknown/after_GenericParser2.cpp \
	EffectsCore/FxUtil.cpp \
	stringed/stringed_hooks.cpp \
	stringed/stringed_interface.cpp \
	stringed/stringed_ingame.cpp \
	punkbuster/pbsv.cpp \
	punkbuster/pbmd5.cpp \
	unknown/after_pbmd5.cpp

OBJS   := $(patsubst %,build/obj/%.o,$(basename $(SRCS)))
CFLAGS := -w -O0 -DNDEBUG -DDEDICATED -DNOUNCRYPT -falign-functions=2 -include build/cod2src/src/compat/gcc334_compat.h \
	-Ibuild/cod2src/src/universal -Ibuild/cod2src/src/qcommon -Ibuild/cod2src/src/game -Ibuild/cod2src/src/game_mp -Ibuild/cod2src/src/server_mp -Ibuild/cod2src/src/bgame -Ibuild/cod2src/src/script \
	-Ibuild/cod2src/src/xanim -Ibuild/cod2src/src/stringed -Ibuild/cod2src/src/unix

build/obj/script/scr_yacc_linux.o: TUFLAGS := -falign-functions=1
build/obj/zlib/adler32.o: TUFLAGS := -falign-functions=1
build/obj/zlib/compress.o: TUFLAGS := -falign-functions=1
build/obj/zlib/deflate.o: TUFLAGS := -falign-functions=1
build/obj/zlib/infblock.o: TUFLAGS := -falign-functions=1
build/obj/zlib/infcodes.o: TUFLAGS := -falign-functions=1
build/obj/zlib/inffast.o: TUFLAGS := -falign-functions=1
build/obj/zlib/inflate.o: TUFLAGS := -falign-functions=1
build/obj/zlib/inftrees.o: TUFLAGS := -falign-functions=1
build/obj/zlib/infutil.o: TUFLAGS := -falign-functions=1
build/obj/zlib/trees.o: TUFLAGS := -falign-functions=1
build/obj/zlib/uncompr.o: TUFLAGS := -falign-functions=1
build/obj/zlib/unzip.o: TUFLAGS := -falign-functions=1
build/obj/zlib/zutil.o: TUFLAGS := -falign-functions=1
build/obj/EffectsCore/FxCurve.o: TUFLAGS := -fno-exceptions
# has a variable named or
build/obj/EffectsCore/FxScheduler.o: TUFLAGS := -fno-operator-names
build/obj/punkbuster/pbmd5.o: TUFLAGS := -fno-exceptions

build/obj/%.o: build/cod2src/src/%.cpp
	@mkdir -p $(@D)
	g++-3.3 $(CFLAGS) $(TUFLAGS) -MMD -MP -c $< -o $@

build/obj/%.o: build/cod2src/src/%.c
	@mkdir -p $(@D)
	gcc-3.3 $(CFLAGS) $(TUFLAGS) -MMD -MP -c $< -o $@

# The original link command.
$(OUT): $(OBJS)
	g++-3.3 -s -o $@ -Wl,-Map,build/link.map -ldl -lpthread $(OBJS)

-include $(OBJS:.o=.d)

endif
