# gfx_d3d_tools.dll (the renderer CoD2Radiant and EffectsEd load), built with Visual C++ .NET 2003 (cl 13.10.3077),
# plain /O2 objects (no /GL): the retail dll lists 184 C + 81 C++ objects and no link-time code generation.
#   make release DXSDK=...   build/release/gfx_d3d_tools.dll
#   make check   ANCHOR=...  release + compare with your own copy of the retail dll

IMAGE  := cod2-msvc71-vs2003-ft
REL    := build/release/gfx_d3d_tools.dll
ANCHOR ?= gfx_d3d_tools.dll
DXSDK  ?= sdk/sum2004
# values recorded in the retail dll: link time, PDB GUID (dll byte order) and number of links over one PDB
LINK_TIME := 2006-01-16 20:14:56
# the export table is one second older: the last link runs a clock that steps 20 ms per time query
EXP_TIME  := 2006-01-16 20:14:55
PDB_GUID  := 22a2713e0c688d4797e10e28d0843f76
PDB_AGE   := 2

ifndef IN_IMAGE

release:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build/tmp
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -v $(abspath $(DXSDK)):/dxsdk:ro -w /w $(IMAGE) sh -c 'ulimit -c 0; TMP=Z:\\tmp TEMP=Z:\\tmp make -k -j$$(nproc) IN_IMAGE=1 FORCE="$(FORCE)" $(REL); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

objs:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build/tmp
	docker run --rm -v $(CURDIR):/w -v $(abspath $(DXSDK)):/dxsdk:ro -w /w $(IMAGE) sh -c 'ulimit -c 0; TMP=Z:\\tmp TEMP=Z:\\tmp make -k -j$$(nproc) IN_IMAGE=1 $(O); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: release
	@sha256sum $(REL) $(ANCHOR)
	cmp $(REL) $(ANCHOR)

clean:
	rm -rf build

.PHONY: release objs check clean

else

include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

CL   := wine /opt/msvc710/Vc7/bin/cl.exe
LINK := wine /opt/msvc710/Vc7/bin/link.exe

# retail: /Oy- (every fn with args keeps an ebp frame), /GS (cookie checks), asserts on
# PDB debug info for the release link only; DBG= for single-file compares
DBG ?= /Zi
PDB = $(if $(DBG),/Fd$(call W,$@).pdb)
OPT := /O2 /Oy- /GS /MT
# retail libjpeg: no ebp frames
JOPT ?= /O2 /GS /MT
CFLAGS := /nologo /c $(OPT) /TP /DWIN32 /D_WIN32 /DWIN32_LEAN_AND_MEAN /DNOMINMAX \
	/DGFX_DLL /DGFX_TOOLS /DGFX_VERSION=13 /DGFX_SMP=0 $(DBG) \
	/FIe:\\projects\\cod2src\\src\\universal\\assertive.h /FIstdint.h /FImsvc_c89.h /FImsvc_gcc_compat.h /FIwin32_compat.h /FIfloat.h /FIprocess.h \
	/DCOD2_PATCH_10 /D_GNU_SOURCE=1 /Disfinite=_finite /Dvsnprintf=_vsnprintf /Dsnprintf=_snprintf \
	/Ie:\\projects\\cod2src\\src\\compat\\msvc \
	/Ie:\\projects\\cod2src\\src /Ie:\\projects\\cod2src\\src\\universal /IZ:\\dxsdk\\Include

CLFLAGS := /nologo /c $(OPT) /DWIN32 /DGFX_DLL /DGFX_TOOLS /DGFX_VERSION=13 /DGFX_SMP=0 $(DBG) \
	/FI.\\universal\\assertive.h /FI.\\compat\\msvc71.h /I.\\compat\\include \
	/I.\\universal /I. /I.\\qcommon /I.\\game /I.\\server_mp /I.\\bgame /I.\\script /I.\\xanim

LFLAGS := /nologo /DLL /DEBUG /PDB:e:\\projects\\cod2\\bin\\gfx_d3d_tools.pdb /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF /BASE:0x10000000 \
	/LIBPATH:Z:\\dxsdk\\Lib /LIBPATH:Z:\\dxsdk\\Lib\\x86

LIBS := d3d9.lib d3dx9.lib DxErr9.lib ddraw.lib kernel32.lib user32.lib gdi32.lib advapi32.lib uuid.lib

# __FILE__ in the asserts records the retail paths, so the files are compiled from a drive E: with the retail
# tree: gfx_d3d from its own folder as .\X.cpp, universal as \projects\cod2src\src\universal\X.cpp
DIR := build/cod2src/src
TREE := build/edrive/projects/cod2src/src
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

build/tree:
	@mkdir -p build/edrive/projects
	@ln -sfn ../../cod2src build/edrive/projects/cod2src
	@touch $@

$(OBJS): Makefile srcs.mk

# header dependencies from /showIncludes (system headers skipped)
deps = awk -v obj=$@ -v dir=$(DIR) -f build/deps.awk build/files.lst $@.log > $@.d

-include $(OBJS:=.d)

win = $(subst /,\\,$(1))
W = Z:\\w\\$(subst /,\\,$(1))

build/obj/gfx_d3d/r_surfbounds.obj: CFLAGS += /Op

build/obj/gfx_d3d/%.obj: DIR := build/cod2src/src/gfx_d3d
build/obj/gfx_d3d/%.obj: build/cod2src/src/gfx_d3d/%.cpp build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE)/gfx_d3d && $(CL) $(CFLAGS) /showIncludes $(PDB) /Fo$(call W,$@) .\\$*.cpp > $(CURDIR)/$@.log 2>&1 || (grep -v including $(CURDIR)/$@.log; false)
	@$(deps)

build/obj/jpeg-6/%.obj: build/cod2src/src/jpeg-6/%.c $(wildcard build/cod2src/src/jpeg-6/*.h)
	@mkdir -p $(dir $@)
	@$(CL) /nologo /c $(JOPT) /TC /DWIN32 /DNO_GETENV $(DBG) $(PDB) /Ie:\\projects\\cod2src\\src\\jpeg-6 /Fo$(call W,$@) $(call W,$<) > $@.log 2>&1 || (cat $@.log; false)

build/obj/%.obj: build/cod2src/src/%.cpp build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE) && $(CL) $(CLFLAGS) /showIncludes $(PDB) /Fo$(call W,$@) \\projects\\cod2src\\src\\$(call win,$*.cpp) > $(CURDIR)/$@.log 2>&1 || (grep -v including $(CURDIR)/$@.log; false)
	@$(deps)

$(REL): $(OBJS) Makefile
	@mkdir -p $(dir $@)
	@printf 'LIBRARY gfx_d3d_tools.dll\nEXPORTS\nGetRefAPI\n' > build/release/gfx.def
	@printf '%s\n' $(call win,$(OBJS)) > build/objs.rsp
	@mkdir -p build/edrive/projects/cod2/bin; rm -f $@ build/release/gfx_d3d_tools.lib build/release/gfx_d3d_tools.exp build/edrive/projects/cod2/bin/gfx_d3d_tools.pdb
	@export FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do \
		FAKETIME='$(LINK_TIME)'; [ $$i = $(PDB_AGE) ] && FAKETIME='@$(EXP_TIME) i0.02'; export FAKETIME; \
		$(LINK) $(LFLAGS) $(FORCE) /DEF:build\\release\\gfx.def /MAP:build\\release\\gfx_d3d_tools.map /OUT:$(call win,$@) @build\\objs.rsp $(LIBS) > build/release/link.log 2>&1 || { tail -30 build/release/link.log; exit 1; }; done

endif
