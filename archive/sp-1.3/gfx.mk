# gfx_d3d_x86_s.dll 1.3 (the singleplayer renderer), built with Visual C++ .NET 2003 (cl 13.10.3077, /GL + link /LTCG).
# Called from Makefile: make gfx-release, make gfx-check.

IMAGE  := cod2-msvc71-vs2003-ft
NAME   := gfx_d3d_x86_s
B      := build/gfx
REL    := $(B)/release/$(NAME).dll
SHA256 := 5b364adca51d945e3af2ec321be0646b38cb61ad129849939aca548d4eefa584
# retail CodeView PDB GUID in dll byte order; guidpin.c feeds it to UuidCreate
PDB_GUID := eff15c37e1f2ff49bc51cf772697a1bc
LIB_FAKETIME := 2006-05-02 00:10:49
DLL_FAKETIME := 2006-05-02 00:10:56
DXSDK  ?= ../sdk/sum2004
JOBS   ?= 4

ifndef IN_IMAGE

# Retail has a fixed image, fixed export/PE timestamps, and a CodeView/PDB record.
release:
	@mkdir -p $(B)/tmp
	@gcc -m32 -shared -fPIC -O2 -o $(B)/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -v $(abspath $(DXSDK)):/dxsdk:ro -w /w $(IMAGE) sh -c 'ulimit -c 0; export TMP=Z:\\w\\$(subst /,\\,$(B))\\tmp; TEMP=$$TMP make -f gfx.mk -j$(JOBS) IN_IMAGE=1 $(REL); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'
	@sha256sum $(REL)

check: release
	echo "$(SHA256)  $(REL)" | sha256sum -c -

.PHONY: release check

else

GFX_VERSION := 13
PDB_DIR := c:\builds\pc_1.3_1_1\pc\cod2\pc

# Link order = retail order: under /LTCG it decides where every function and variable lands.
# universal/: shared with the client; GFX_DLL marks the lines only one of the two binaries has.
# unknown/*.cpp: files that hold only their marker; the original file names are unknown.
SRCS := \
	unknown/before_r_bsp.cpp \
	gfx_d3d/r_bsp.cpp \
	gfx_d3d/r_bsp_load_obj.cpp \
	gfx_d3d/r_buffers.cpp \
	gfx_d3d/r_caps.cpp \
	gfx_d3d/r_cmds.cpp \
	gfx_d3d/r_debug.cpp \
	gfx_d3d/r_devgui.cpp \
	gfx_d3d/r_dpvs.cpp \
	gfx_d3d/r_dvars.cpp \
	unknown/after_r_dvars.cpp \
	gfx_d3d/r_flares.cpp \
	gfx_d3d/r_fog.cpp \
	gfx_d3d/r_font.cpp \
	gfx_d3d/r_font_load_obj.cpp \
	gfx_d3d/r_image.cpp \
	gfx_d3d/r_image_load_common.cpp \
	gfx_d3d/r_image_load_obj.cpp \
	gfx_d3d/r_image_wavelet.cpp \
	gfx_d3d/r_imagedecode.cpp \
	gfx_d3d/r_init.cpp \
	gfx_d3d/r_jpeg.cpp \
	gfx_d3d/r_light.cpp \
	gfx_d3d/r_light_load_obj.cpp \
	unknown/after_r_light_load_obj.cpp \
	gfx_d3d/r_marks.cpp \
	gfx_d3d/r_material.cpp \
	gfx_d3d/r_material_load_obj.cpp \
	gfx_d3d/r_materialtweaker.cpp \
	unknown/after_r_materialtweaker.cpp \
	gfx_d3d/r_model.cpp \
	gfx_d3d/r_model_load_obj.cpp \
	gfx_d3d/r_outdoor.cpp \
	unknown/after_r_outdoor.cpp \
	gfx_d3d/r_rendercmds.cpp \
	gfx_d3d/r_rendertarget.cpp \
	gfx_d3d/r_scene.cpp \
	gfx_d3d/r_screenshot.cpp \
	gfx_d3d/r_shadowcookie.cpp \
	gfx_d3d/r_sky.cpp \
	gfx_d3d/r_sky_load_obj.cpp \
	gfx_d3d/r_specularityimage.cpp \
	gfx_d3d/r_splitscreen.cpp \
	gfx_d3d/r_staticmodel.cpp \
	gfx_d3d/r_staticmodel_load_obj.cpp \
	gfx_d3d/r_staticmodelcache.cpp \
	gfx_d3d/r_surfbounds.cpp \
	gfx_d3d/r_texturemem.cpp \
	gfx_d3d/r_utils.cpp \
	gfx_d3d/r_water.cpp \
	gfx_d3d/r_water_load_obj.cpp \
	gfx_d3d/r_xsurface.cpp \
	gfx_d3d/r_xsurface_load_obj.cpp \
	unknown/after_r_xsurface_load_obj.cpp \
	gfx_d3d/r_xsurface_optimize.cpp \
	gfx_d3d/rb_backend.cpp \
	gfx_d3d/rb_debug.cpp \
	unknown/after_rb_debug_1.cpp \
	unknown/after_rb_debug_2.cpp \
	gfx_d3d/rb_fog.cpp \
	gfx_d3d/rb_imagefilter.cpp \
	gfx_d3d/rb_imagetouch.cpp \
	gfx_d3d/rb_light.cpp \
	gfx_d3d/rb_logfile.cpp \
	gfx_d3d/rb_shade.cpp \
	gfx_d3d/rb_sky.cpp \
	gfx_d3d/rb_state.cpp \
	gfx_d3d/rb_stats.cpp \
	gfx_d3d/rb_tess.cpp \
	universal/surfaceflags.cpp \
	jpeg-6b/jcapimin.c \
	jpeg-6b/jcapistd.c \
	jpeg-6b/jccoefct.c \
	jpeg-6b/jccolor.c \
	jpeg-6b/jcdctmgr.c \
	jpeg-6b/jchuff.c \
	jpeg-6b/jcinit.c \
	jpeg-6b/jcmainct.c \
	jpeg-6b/jcmarker.c \
	jpeg-6b/jcmaster.c \
	jpeg-6b/jcomapi.c \
	jpeg-6b/jcparam.c \
	jpeg-6b/jcphuff.c \
	jpeg-6b/jcprepct.c \
	jpeg-6b/jcsample.c \
	jpeg-6b/jctrans.c \
	jpeg-6b/jdapimin.c \
	jpeg-6b/jdapistd.c \
	jpeg-6b/jdatadst.c \
	jpeg-6b/jdatasrc.c \
	jpeg-6b/jdcoefct.c \
	jpeg-6b/jdcolor.c \
	jpeg-6b/jddctmgr.c \
	jpeg-6b/jdhuff.c \
	jpeg-6b/jdinput.c \
	jpeg-6b/jdmainct.c \
	jpeg-6b/jdmarker.c \
	jpeg-6b/jdmaster.c \
	jpeg-6b/jdmerge.c \
	jpeg-6b/jdphuff.c \
	jpeg-6b/jdpostct.c \
	jpeg-6b/jdsample.c \
	jpeg-6b/jdtrans.c \
	jpeg-6b/jerror.c \
	jpeg-6b/jfdctflt.c \
	jpeg-6b/jfdctfst.c \
	jpeg-6b/jfdctint.c \
	jpeg-6b/jidctflt.c \
	jpeg-6b/jidctfst.c \
	jpeg-6b/jidctint.c \
	jpeg-6b/jidctred.c \
	jpeg-6b/jmemmgr.c \
	jpeg-6b/jmemnobs.c \
	jpeg-6b/jquant1.c \
	jpeg-6b/jquant2.c \
	jpeg-6b/jutils.c \
	universal/com_convexhull.cpp \
	universal/com_math.cpp \
	universal/com_shared.cpp \
	universal/fft.cpp \
	universal/q_parse.cpp \
	universal/q_shared.cpp \
	gfx_d3d/common.cpp
OBJS := $(patsubst %,$(B)/obj/%.obj,$(basename $(SRCS)))

CL   := wine /opt/msvc710/Vc7/bin/cl.exe
LINK := wine /opt/msvc710/Vc7/bin/link.exe

CFLAGS := /nologo /c /O2 /GL /MT /TP /DNDEBUG /DWIN32 /D_WIN32 /DWIN32_LEAN_AND_MEAN /DNOMINMAX \
	/DGFX_DLL /DGFX_SP /DCOD2SP /DGFX_VERSION=$(GFX_VERSION) /Zi \
	/FIstdint.h /FImsvc_c89.h /FImsvc_gcc_compat.h /FIwin32_compat.h /FIfloat.h /FIprocess.h \
	/DCOD2_PATCH_10 /D_GNU_SOURCE=1 /Disfinite=_finite /Dvsnprintf=_vsnprintf /Dsnprintf=_snprintf \
	/IZ:\\w\\src\\compat\\msvc /IZ:\\w\\src /I. /IZ:\\dxsdk\\Include

CLFLAGS := /nologo /c /O2 /GL /MT /DNDEBUG /DWIN32 /DGFX_DLL /DGFX_SP /DCOD2SP /DGFX_VERSION=$(GFX_VERSION) /Zi \
	/FI.\\compat\\msvc71.h /I.\\compat\\include \
	/I.\\universal /I. /I.\\qcommon /I.\\game /I.\\server_mp /I.\\bgame /I.\\script /I.\\xanim

LFLAGS := /nologo /DLL /LTCG /DEBUG /OPT:NOREF /OPT:NOICF /BASE:0x10000000 \
	/LIBPATH:Z:\\dxsdk\\Lib /LIBPATH:Z:\\dxsdk\\Lib\\x86

LIBS := d3d9.lib d3dx9.lib DxErr9.lib ddraw.lib kernel32.lib user32.lib gdi32.lib advapi32.lib uuid.lib

win = $(subst /,\\,$(1))
BW = $(call win,$(B))
W = Z:\\w\\$(subst /,\\,$(1))

$(B)/obj/gfx_d3d/r_surfbounds.obj: CFLAGS += /Op

# header dependencies from /showIncludes (system headers skipped)
deps = awk '/including file:/{sub(/.*including file: */,""); gsub(/\\/,"/"); if ($$0 ~ /^[zZ]:\/(opt|dxsdk)/) next; \
	sub(/^[zZ]:\/w\//,""); sub(/^(\.\/)+/,"src/"); while (sub(/\/[^\/.][^\/]*\/\.\.\//,"/")); \
	sub(/\/headers\/pc\//,"/headers/PC/"); sub(/\/headers\/mac\//,"/headers/Mac/"); \
	sub(/\/effectscore\//,"/EffectsCore/"); \
	print "$@: " $$0; print $$0 ":"}' $@.log > $@.d

-include $(OBJS:=.d)

$(B)/obj/gfx_d3d/%.obj: src/gfx_d3d/%.cpp
	@mkdir -p $(dir $@)
	@$(CL) $(CFLAGS) /showIncludes /Fd$(call W,$@).pdb /Fo$(call W,$@) $(call W,$<) > $@.log 2>&1 || (grep -v including $@.log; false)
	@$(deps)

$(B)/obj/jpeg-6b/%.obj: src/jpeg-6b/%.c $(wildcard src/jpeg-6b/*.h)
	@mkdir -p $(dir $@)
	@$(CL) /nologo /c /O2 /GL /MT /TC /DNDEBUG /DWIN32 /DNO_GETENV /Zi /Fd$(call W,$@).pdb /IZ:\\w\\src\\jpeg-6b /Fo$(call W,$@) $(call W,$<) > $@.log 2>&1 || (cat $@.log; false)

$(B)/obj/%.obj: src/%.cpp
	@mkdir -p $(dir $@)
	@cd src && $(CL) $(CLFLAGS) /showIncludes /Fd$(call W,$@).pdb /Fo$(call W,$@) .\\$(call win,$*.cpp) > ../$@.log 2>&1 || (grep -v including ../$@.log; false)
	@$(deps)

$(REL): $(OBJS) gfx.mk
	@mkdir -p $(dir $@) "$$(winepath -u '$(PDB_DIR)')"
	@printf 'LIBRARY $(NAME).dll\nEXPORTS\nGetRefAPI\n' > $(B)/release/gfx.def
	@printf '%s\n' $(call win,$(OBJS)) > $(B)/objs.rsp
	wineserver -k 2>/dev/null; export TZ=UTC LD_PRELOAD="$(wildcard /usr/lib/*/faketime/libfaketime.so.1) $(CURDIR)/$(B)/guidpin.so"; \
	FAKETIME='$(LIB_FAKETIME)' $(LINK) /lib /nologo /DEF:$(BW)\\release\\gfx.def /MACHINE:X86 /OUT:$(BW)\\release\\$(NAME).lib > $(B)/release/lib.log 2>&1 || { cat $(B)/release/lib.log; exit 1; }; \
	FAKETIME='$(DLL_FAKETIME)' GUIDPIN=$(PDB_GUID) $(LINK) $(LFLAGS) '/PDB:$(PDB_DIR)\$(NAME).pdb' /MAP:$(BW)\\release\\$(NAME).map /OUT:$(call win,$@) @$(BW)\\objs.rsp $(BW)\\release\\$(NAME).exp $(LIBS) > $(B)/release/link.log 2>&1 || { tail -20 $(B)/release/link.log; exit 1; }
	@! grep -E 'LNK2001|LNK2019|fatal error' $(B)/release/link.log
	@cp "$$(winepath -u '$(PDB_DIR)\$(NAME).pdb')" $(B)/release/$(NAME).pdb

endif
