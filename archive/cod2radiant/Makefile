# CoD2Radiant.exe 1.0, built with Visual C++ .NET 2003 (cl 13.10.3077, /GL + link /LTCG) and MFC 7.1.
#
#   make toolchain  build the compiler image (needs your own copy of the compiler, see README.md)
#   make            build/CoD2Radiant.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/CoD2Radiant.exe
ANCHOR ?= CoD2Radiant.exe
# Perforce client API: 3 libraries and 11 headers in one folder, see README.md
P4API  ?= p4api
P4LIBS := libclient.lib librpc.lib libsupp.lib
P4HDRS := $(addsuffix .h,clientapi clientmerge clientuser error filesys handler keepalive p4tags stdhdrs strbuf strdict)
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-03-04 00:55:10
PDB_GUID  := 1cfa75a9b3171143969d42d9bf9c2dc3
PDB_AGE   := 4

ifndef IN_IMAGE

$(OUT) all:
	@mkdir -p build/p4
	@cp -p $(addprefix $(P4API)/,$(P4LIBS) $(P4HDRS)) build/p4/
	@cp $(ANCHOR) build/retail.exe
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) toolchain

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

# Link order = retail order: with /LTCG it decides where every function and variable lands.
SRCS := \
	radiant/AdvCurveDlg.cpp \
	radiant/cameratargetdlg.cpp \
	radiant/CamWnd.cpp \
	radiant/CapDialog.cpp \
	libs/cmdlib/cmdlib.cpp \
	radiant/com_tools.cpp \
	radiant/CommandsDlg.cpp \
	radiant/DialogInfo.cpp \
	radiant/DialogThick.cpp \
	radiant/dlgcamera.cpp \
	radiant/DlgEvent.cpp \
	radiant/draw.cpp \
	radiant/EditWnd.cpp \
	radiant/EntityListDlg.cpp \
	radiant/filtersettings.cpp \
	radiant/FindTextureDlg.cpp \
	radiant/GfxWrapper.cpp \
	radiant/KeyValueSelectDlg.cpp \
	radiant/LstToolBar.cpp \
	radiant/MainFrm.cpp \
	radiant/MapInfo.cpp \
	radiant/mapparsing.cpp \
	radiant/mesh.c \
	radiant/ModelDlg.cpp \
	radiant/NameDlg.cpp \
	radiant/NewProjDlg.cpp \
	radiant/PatchDensityDlg.cpp \
	radiant/PatchDialog.cpp \
	radiant/perforce_util.cpp \
	radiant/Pmesh.cpp \
	radiant/PrefsDlg.cpp \
	radiant/RADEditWnd.cpp \
	radiant/Radiant.cpp \
	radiant/RotateDlg.cpp \
	radiant/ScaleDialog.cpp \
	radiant/StdAfx.cpp \
	radiant/SurfaceDlg.cpp \
	radiant/TerrainDensityDlg.cpp \
	radiant/TexEdit.cpp \
	radiant/TextureBar.cpp \
	radiant/TextureLayout.cpp \
	common/texturevecs.cpp \
	radiant/TexWnd.cpp \
	radiant/Undo.cpp \
	radiant/VehicleDlg.cpp \
	radiant/VertEditDlg.cpp \
	radiant/Winding.cpp \
	radiant/XYWnd.cpp \
	radiant/ZWnd.cpp \
	radiant/brush.cpp \
	radiant/csg.cpp \
	radiant/drag.cpp \
	radiant/eclass.cpp \
	radiant/entity.cpp \
	radiant/map.cpp \
	radiant/mru.cpp \
	radiant/points.cpp \
	radiant/qe3.cpp \
	radiant/select.cpp \
	radiant/vertsel.cpp \
	radiant/win_dlg.cpp \
	radiant/win_ent.cpp \
	radiant/win_main.cpp \
	radiant/win_qe3.cpp \
	radiant/z.cpp \
	universal/assertive.cpp \
	universal/com_files.cpp \
	universal/com_math.cpp \
	universal/com_memory.cpp \
	universal/com_shared.cpp \
	universal/dvar.cpp \
	universal/g_vehicle_path.cpp \
	universal/linearmapping.cpp \
	universal/q_noise.cpp \
	universal/q_parse.cpp \
	universal/q_shared.cpp \
	universal/win_common.cpp \
	universal/win_threads.cpp \
	universal/splines/math_angles.cpp \
	universal/splines/math_matrix.cpp \
	universal/splines/math_quaternion.cpp \
	universal/splines/math_vector.cpp \
	universal/splines/splines.cpp \
	universal/splines/util_str.cpp \
	xanim/dobj.cpp \
	script/scr_memorytree.cpp \
	script/scr_stringlist.cpp \
	xanim/xanim.cpp \
	xanim/xmodel.cpp \
	xanim/xmodel_load_obj.cpp \
	xanim/xmodel_utils.cpp \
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
	zlib/zutil.c

OBJS := $(addprefix build/obj/,$(addsuffix .obj,$(basename $(SRCS))))

CFLAGS  := /nologo /c /O2 /Oy- /Op /GS /GL
MFC     := /GX /GR
PCH     := /Yustdafx.h
build/obj/radiant/%.obj: TUFLAGS := $(MFC) $(PCH)
build/obj/radiant/StdAfx.obj: TUFLAGS := $(MFC) /Ycstdafx.h
# these do not use the precompiled header
build/obj/radiant/com_tools.obj \
build/obj/radiant/mapparsing.obj \
build/obj/radiant/ModelDlg.obj \
build/obj/radiant/NewProjDlg.obj \
build/obj/radiant/perforce_util.obj \
build/obj/radiant/VehicleDlg.obj \
build/obj/radiant/VertEditDlg.obj \
build/obj/radiant/csg.obj \
build/obj/radiant/z.obj: TUFLAGS := $(MFC)
build/obj/radiant/mesh.obj: TUFLAGS :=
build/obj/universal/g_vehicle_path.obj: TUFLAGS := $(MFC) $(PCH) '/Ie:\trees\cod2src\radiant'
build/obj/universal/assertive.obj build/obj/universal/splines/splines.obj build/obj/universal/splines/util_str.obj: TUFLAGS := /GX
# zlib is built without /Oy- and /Op
ZLIB := build/obj/zlib/adler32.obj build/obj/zlib/compress.obj build/obj/zlib/infblock.obj build/obj/zlib/infcodes.obj build/obj/zlib/inffast.obj build/obj/zlib/inflate.obj build/obj/zlib/inftrees.obj build/obj/zlib/infutil.obj build/obj/zlib/trees.obj build/obj/zlib/uncompr.obj build/obj/zlib/deflate.obj
$(ZLIB): CFLAGS := /nologo /c /O2 /GS /GL
build/obj/zlib/deflate.obj: TUFLAGS := /Ob1

# __FILE__ in the asserts records the retail paths, so the files are compiled from a drive E: with the retail
# tree: radiant\ from its own folder as .\X.cpp, everything else as \trees\cod2src\...
TREE := build/edrive/trees/cod2src
BIN  := /opt/msvc710/Vc7/bin
win   = $(subst /,\,$(1))
out   = '/Fo$(call win,Z:$(CURDIR)/$@)' '/Fp$(call win,Z:$(CURDIR)/build/radiant.pch)'
HEADERS := $(shell find src -name '*.h')

build/tree: Makefile $(HEADERS) $(addprefix src/,$(SRCS))
	@rm -rf build/edrive
	@mkdir -p $(TREE)/radiant $(TREE)/src build/edrive/trees/cod2/bin
	@ln -s $(CURDIR)/src/common $(CURDIR)/src/libs $(TREE)/
	@ln -s $(CURDIR)/src/radiant/* $(CURDIR)/build/p4 $(TREE)/radiant/
	@ln -s $(filter-out %/radiant %/common %/libs %/res,$(wildcard $(CURDIR)/src/*)) $(TREE)/src/
	@touch $@

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/radiant/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE)/radiant && wine $(BIN)/cl.exe $(CFLAGS) $(TUFLAGS) $(out) .\\$(notdir $(filter radiant/$*.%,$(SRCS))) > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

build/obj/common/%.obj build/obj/libs/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE) && wine $(BIN)/cl.exe $(CFLAGS) $(TUFLAGS) $(out) '$(call win,/trees/cod2src/$(filter %/$*.cpp,$(SRCS)))' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

build/obj/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE) && wine $(BIN)/cl.exe $(CFLAGS) $(TUFLAGS) $(out) '$(call win,/trees/cod2src/src/$(filter $*.%,$(SRCS)))' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

# StdAfx.cpp writes the precompiled header the other files read
$(filter-out build/obj/radiant/StdAfx.obj,$(OBJS)): | build/obj/radiant/StdAfx.obj

# dialogs and menus are in src/res/CoD2Radiant.rc; the pictures come from your own retail exe
build/res/radiant.res: src/res/CoD2Radiant.rc tools/images.py
	@python3 tools/images.py build/retail.exe build/res
	@cp src/res/CoD2Radiant.rc build/res/
	@cd build/res && wine $(BIN)/rc.exe /fo radiant.res CoD2Radiant.rc > rc.log 2>&1 || (cat rc.log; false)

# the library order is retail's too
LIBS := build/p4/libclient.lib build/p4/librpc.lib build/p4/libsupp.lib delayimp.lib nafxcw.lib libcmt.lib libcpmt.lib \
	kernel32.lib user32.lib gdi32.lib comdlg32.lib winspool.lib advapi32.lib shell32.lib comctl32.lib shlwapi.lib \
	ole32.lib oleaut32.lib uuid.lib atls.lib ws2_32.lib oleacc.lib
LFLAGS := /NOLOGO /SUBSYSTEM:WINDOWS,4.0 /FIXED /BASE:0x400000 /DEBUG /PDB:e:\trees\cod2\bin\CoD2Radiant.pdb \
	/DELAYLOAD:OLEACC.dll /LTCG /OUT:$(OUT) /MAP:build/CoD2Radiant.map

$(OUT): $(OBJS) build/res/radiant.res Makefile
	@rm -f $@ build/edrive/trees/cod2/bin/CoD2Radiant.pdb
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) build/res/radiant.res winmm.lib $(LIBS) > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
