# asset_manager.exe 1.0 (Call of Duty 2 mod tools), built with Visual C++ .NET 2003 (cl 13.10.3077) and MFC 7.1 (DLL).
#
#   make toolchain  build the compiler image (the one of ../cod2radiant, see README.md)
#   make            build/asset_manager.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/asset_manager.exe
ANCHOR ?= asset_manager.exe
# folder with mfc71.lib and mfcs71.lib, see README.md
MFCLIB ?= mfclib
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2005-10-07 00:13:44
PDB_GUID  := 9481933046d39f44ac38f3995caf85c8
PDB_AGE   := 3

ifndef IN_IMAGE

$(OUT) all:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build/lib
	@install -m644 $(ANCHOR) build/retail.exe
	@install -m644 $(MFCLIB)/mfc71.lib $(MFCLIB)/mfcs71.lib build/lib/
	@cp ../../tools/images.py build/
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../../toolchains/msvc71

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

MAKEFLAGS += -r   # no built-in yacc rule for grammar.y
include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

CFLAGS := /nologo /c /showIncludes /MD /O2 /GS /EHsc /D_AFXDLL /D_WINDOWS /DWIN32
BIN    := /opt/msvc710/Vc7/bin
win     = $(subst /,\,$(1))

# __FILE__ in the asserts records the retail path: every file is compiled from e:\trees\asset_manager\asset_manager as .\X.cpp
TREE := build/edrive/trees/asset_manager/asset_manager

build/tree:
	@mkdir -p $(dir $(TREE)) build/cod2src/asset_manager/Release
	@ln -sfn ../../../cod2src/asset_manager $(TREE)
	@touch $@

$(OBJS): build/tree Makefile srcs.mk
$(foreach s,$(SRCS),$(eval build/obj/$(basename $s).obj: build/cod2src/asset_manager/$s))

# header dependencies from /showIncludes (system headers skipped)
deps = awk -v obj=$@ -v dir=$(DIR) -f build/deps.awk build/files.lst $@.log > $@.d
DIR := build/cod2src/asset_manager

-include $(OBJS:=.d)

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/%.obj:
	@mkdir -p $(dir $@)
	@cd $(TREE) && wine $(BIN)/cl.exe $(CFLAGS) '/Fo$(call win,Z:$(CURDIR)/$@)' '.\$(filter $*.%,$(SRCS))' > $(CURDIR)/$@.log 2>&1 || (grep -v including $(CURDIR)/$@.log; false)
	@$(deps)

# the dialogs and menus are in asset_manager.rc; the pictures come from your own retail exe
build/res/asset_manager.res: build/cod2src/asset_manager/asset_manager.rc
	@python3 build/images.py build/retail.exe build/res
	@cp $< build/res/
	@cd build/res && wine $(BIN)/rc.exe /fo asset_manager.res asset_manager.rc > rc.log 2>&1 || (cat rc.log; false)

LFLAGS := /NOLOGO /SUBSYSTEM:WINDOWS,4.0 /FIXED /BASE:0x400000 /INCREMENTAL:NO /OPT:NOREF /DEBUG \
	/PDB:e:\trees\asset_manager\asset_manager\Release\asset_manager.pdb /LIBPATH:build/lib \
	/OUT:$(OUT) /MAP:build/asset_manager.map

$(OUT): $(OBJS) build/res/asset_manager.res Makefile
	@rm -f $@ $(TREE)/Release/asset_manager.pdb
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) build/res/asset_manager.res winmm.lib imagehlp.lib > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
