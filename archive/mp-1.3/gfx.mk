# gfx_d3d_mp_x86_s.dll 1.3 (the renderer), built with Visual C++ .NET 2003 (cl 13.10.3077, /GL + link /LTCG).
# Called from Makefile: make gfx-release, make gfx-check, or make check for both binaries.
#   make -f gfx.mk release DXSDK=...    build/gfx/release/gfx_d3d_mp_x86_s.dll
#   make -f gfx.mk check   ANCHOR=...   release + compare with your own copy of the retail dll

IMAGE  := cod2-msvc71-vs2003-ft
REL    := build/gfx/release/gfx_d3d_mp_x86_s.dll
ANCHOR ?= gfx_d3d_mp_x86_s.dll
# retail 1.3 CodeView PDB GUID in dll byte order; guidpin.c feeds it to UuidCreate
PDB_GUID := 40c225c94516bc42a9dd5275098e63cf
DXSDK  ?= sdk/sum2004

ifndef IN_IMAGE

# Retail has a fixed image, fixed export/PE timestamps, and a CodeView/PDB record.
release:
	@mkdir -p build/gfx/tmp
	@gcc -m32 -shared -fPIC -O2 -o build/gfx/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -v $(abspath $(DXSDK)):/dxsdk:ro -w /w $(IMAGE) sh -c 'ulimit -c 0; TMP=Z:\\w\\build\\gfx\\tmp TEMP=Z:\\w\\build\\gfx\\tmp make -f gfx.mk -j$$(nproc) IN_IMAGE=1 $(REL); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'
	@sha256sum $(REL) $(ANCHOR)

check: release
	python3 tools/shameter.py $(REL) $(ANCHOR) | tail -1
	cmp $(REL) $(ANCHOR)

clean:
	rm -rf build/gfx

.PHONY: release check clean

else

GFX_VERSION := 13
PDB_DIR := c:\builds\pc_1.3_1_1\pc\cod2\pc
LIB_FAKETIME := 2006-05-02 00:08:25
DLL_FAKETIME := 2006-05-02 00:08:32

# Link order = retail order: under /LTCG it decides where every function and variable lands.
# universal/: shared with the client; GFX_DLL marks the lines only one of the two binaries has.
# unknown/empty_1..10.cpp: empty objects that stand in for 10 more compiled files the retail link contains.
SRCS := \
	gfx_d3d/r_bsp.cpp \
	gfx_d3d/r_bsp_load_obj.cpp \
	gfx_d3d/r_buffers.cpp \
	gfx_d3d/r_caps.cpp \
	gfx_d3d/r_cmds.cpp \
	gfx_d3d/r_debug.cpp \
	gfx_d3d/r_dpvs.cpp \
	gfx_d3d/r_dvars.cpp \
	gfx_d3d/r_flares.cpp \
	gfx_d3d/r_fog.cpp \
	gfx_d3d/r_font.cpp \
	gfx_d3d/r_font_load_obj.cpp \
	gfx_d3d/r_image.cpp \
	gfx_d3d/r_image_load_common.cpp \
	gfx_d3d/r_image_load_obj.cpp \
	gfx_d3d/r_image_wavelet.cpp \
	gfx_d3d/r_init.cpp \
	gfx_d3d/r_jpeg.cpp \
	gfx_d3d/r_light.cpp \
	gfx_d3d/r_light_load_obj.cpp \
	gfx_d3d/r_marks.cpp \
	gfx_d3d/r_material.cpp \
	gfx_d3d/r_material_load_obj.cpp \
	gfx_d3d/r_model.cpp \
	gfx_d3d/r_model_load_obj.cpp \
	gfx_d3d/r_outdoor.cpp \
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
	gfx_d3d/r_xsurface_optimize.cpp \
	gfx_d3d/rb_backend.cpp \
	gfx_d3d/rb_debug.cpp \
	gfx_d3d/rb_fog.cpp \
	gfx_d3d/rb_imagefilter.cpp \
	gfx_d3d/rb_imagetouch.cpp \
	gfx_d3d/rb_light.cpp \
	gfx_d3d/rb_logfile.cpp \
	gfx_d3d/rb_shade.cpp \
	gfx_d3d/rb_sky.cpp \
	gfx_d3d/rb_state.cpp \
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
	gfx_d3d/common.cpp \
	unknown/empty_1.cpp \
	unknown/empty_2.cpp \
	unknown/empty_3.cpp \
	unknown/empty_4.cpp \
	unknown/empty_5.cpp \
	unknown/empty_6.cpp \
	unknown/empty_7.cpp \
	unknown/empty_8.cpp \
	unknown/empty_9.cpp \
	unknown/empty_10.cpp
OBJS := $(patsubst %,build/gfx/obj/%.obj,$(basename $(SRCS)))

CL   := wine /opt/msvc710/Vc7/bin/cl.exe
LINK := wine /opt/msvc710/Vc7/bin/link.exe

CFLAGS := /nologo /c /O2 /GL /MT /TP /DNDEBUG /DWIN32 /D_WIN32 /DWIN32_LEAN_AND_MEAN /DNOMINMAX \
	/DGFX_DLL /DGFX_VERSION=$(GFX_VERSION) /Zi \
	/FIstdint.h /FImsvc_c89.h /FImsvc_gcc_compat.h /FIwin32_compat.h /FIfloat.h /FIprocess.h \
	/DCOD2_PATCH_10 /D_GNU_SOURCE=1 /Disfinite=_finite /Dvsnprintf=_vsnprintf /Dsnprintf=_snprintf \
	/IZ:\\w\\src\\oc\\shims /IZ:\\w\\src\\oc\\shims\\msvc /IZ:\\w\\src\\oc\\shims\\posix \
	/IZ:\\w\\src\\oc\\headers /IZ:\\w\\src\\oc /IZ:\\w\\src /I. /IZ:\\dxsdk\\Include

CLFLAGS := /nologo /c /O2 /GL /MT /DNDEBUG /DWIN32 /DGFX_DLL /DGFX_VERSION=$(GFX_VERSION) /Zi \
	/FI.\\compat\\msvc71.h /I.\\compat\\include \
	/I.\\universal /I. /I.\\qcommon /I.\\game /I.\\server_mp /I.\\bgame /I.\\script /I.\\xanim

LFLAGS := /nologo /DLL /LTCG /DEBUG /OPT:NOREF /OPT:NOICF /BASE:0x10000000 \
	/LIBPATH:Z:\\dxsdk\\Lib /LIBPATH:Z:\\dxsdk\\Lib\\x86

LIBS := d3d9.lib d3dx9.lib DxErr9.lib ddraw.lib kernel32.lib user32.lib gdi32.lib advapi32.lib uuid.lib

win = $(subst /,\\,$(1))
W = Z:\\w\\$(subst /,\\,$(1))

build/gfx/obj/gfx_d3d/r_surfbounds.obj: CFLAGS += /Op

# header dependencies from /showIncludes (system headers skipped)
deps = awk '/including file:/{sub(/.*including file: */,""); gsub(/\\/,"/"); if ($$0 ~ /^[zZ]:\/(opt|dxsdk)/) next; \
	sub(/^[zZ]:\/w\/src\//,"src/"); sub(/^(\.\/)+/,"src/"); while (sub(/\/[^\/.][^\/]*\/\.\.\//,"/")); \
	sub(/\/headers\/pc\//,"/headers/PC/"); sub(/\/headers\/mac\//,"/headers/Mac/"); \
	sub(/\/effectscore\//,"/EffectsCore/"); \
	print "$@: " $$0; print $$0 ":"}' $@.log > $@.d

-include $(OBJS:=.d)

build/gfx/obj/gfx_d3d/%.obj: src/gfx_d3d/%.cpp
	@mkdir -p $(dir $@)
	@$(CL) $(CFLAGS) /showIncludes /Fd$(call W,$@).pdb /Fo$(call W,$@) $(call W,$<) > $@.log 2>&1 || (grep -v including $@.log; false)
	@$(deps)

build/gfx/obj/jpeg-6b/%.obj: src/jpeg-6b/%.c $(wildcard src/jpeg-6b/*.h)
	@mkdir -p $(dir $@)
	@$(CL) /nologo /c /O2 /GL /MT /TC /DNDEBUG /DWIN32 /DNO_GETENV /Zi /Fd$(call W,$@).pdb /IZ:\\w\\src\\jpeg-6b /Fo$(call W,$@) $(call W,$<) > $@.log 2>&1 || (cat $@.log; false)

build/gfx/obj/%.obj: src/%.cpp
	@mkdir -p $(dir $@)
	@cd src && $(CL) $(CLFLAGS) /showIncludes /Fd$(call W,$@).pdb /Fo$(call W,$@) .\\$(call win,$*.cpp) > ../$@.log 2>&1 || (grep -v including ../$@.log; false)
	@$(deps)

$(REL): $(OBJS) gfx.mk
	@mkdir -p $(dir $@) "$$(winepath -u '$(PDB_DIR)')"
	@printf 'LIBRARY gfx_d3d_mp_x86_s.dll\nEXPORTS\nGetRefAPI\n' > build/gfx/release/gfx.def
	@printf '%s\n' $(call win,$(OBJS)) > build/gfx/objs.rsp
	wineserver -k 2>/dev/null; export TZ=UTC LD_PRELOAD="$(wildcard /usr/lib/*/faketime/libfaketime.so.1) $(CURDIR)/build/gfx/guidpin.so"; \
	FAKETIME='$(LIB_FAKETIME)' $(LINK) /lib /nologo /DEF:build\\gfx\\release\\gfx.def /MACHINE:X86 /OUT:build\\gfx\\release\\gfx_d3d_mp_x86_s.lib > build/gfx/release/lib.log 2>&1 || { cat build/gfx/release/lib.log; exit 1; }; \
	FAKETIME='$(DLL_FAKETIME)' GUIDPIN=$(PDB_GUID) $(LINK) $(LFLAGS) '/PDB:$(PDB_DIR)\gfx_d3d_mp_x86_s.pdb' /MAP:build\\gfx\\release\\gfx_d3d_mp_x86_s.map /OUT:$(call win,$@) @build\\gfx\\objs.rsp build\\gfx\\release\\gfx_d3d_mp_x86_s.exp $(LIBS) > build/gfx/release/link.log 2>&1 || { tail -20 build/gfx/release/link.log; exit 1; }
	@! grep -E 'LNK2001|LNK2019|fatal error' build/gfx/release/link.log
	@cp "$$(winepath -u '$(PDB_DIR)\gfx_d3d_mp_x86_s.pdb')" build/gfx/release/gfx_d3d_mp_x86_s.pdb

endif
