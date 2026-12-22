# CoD2_EffectsEd.exe 1.0, built with Visual C++ .NET 2003 (cl 13.10.3077) and MFC 7.1.
#
#   make toolchain  build the compiler image (the one of ../cod2radiant, see its README.md)
#   make            build/CoD2_EffectsEd.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/CoD2_EffectsEd.exe
ANCHOR ?= CoD2_EffectsEd.exe
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-01-17 03:34:58
PDB_GUID  := 4694516ebe75c74e9713db7344e94d15
PDB_AGE   := 10

ifndef IN_IMAGE

$(OUT) all:
	@mkdir -p build
	@install -m644 $(ANCHOR) build/retail.exe
	@cp ../cod2radiant/tools/images.py build/
	@gcc -m32 -shared -fPIC -O2 -o build/guidpin.so guidpin.c
	docker run --rm -v $(CURDIR):/w -w /w $(IMAGE) sh -c 'ulimit -c 0; make -j$$(nproc) IN_IMAGE=1 $(OUT); s=$$?; chown -R $(shell id -u):$(shell id -g) build; exit $$s'

check: $(OUT)
	@sha256sum $(OUT) $(ANCHOR)
	cmp $(OUT) $(ANCHOR)

toolchain:
	docker build -t $(IMAGE) ../cod2radiant/toolchain

clean:
	rm -rf build

.PHONY: $(OUT) all check toolchain clean

else

include srcs.mk
obj   = $(patsubst %,build/obj/%.obj,$(basename $(1)))
OBJS := $(call obj,$(SRCS))

OPT    ?= /O2 /GS /GX
BIN    := /opt/msvc710/Vc7/bin
win     = $(subst /,\,$(1))
out     = '/Fo$(call win,Z:$(CURDIR)/$@)'

# __FILE__ in the asserts records the retail paths: the editor and the effects code are compiled from their own
# folders as .\X.cpp, the rest as \projects\cod2src\<path>
TREE := build/edrive/projects/cod2src
HEADERS := $(shell find src -name '*.h')

build/tree: Makefile $(HEADERS) $(addprefix src/,$(SRCS) $(CORE))
	@rm -rf build/edrive
	@mkdir -p build/edrive/projects
	@cp -r src $(TREE)
	@mkdir -p $(TREE)/EffectsEd/Release
	@touch $@

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/EffectsEd/%.obj build/obj/src/EffectsCore/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE)/$(patsubst build/obj/%/,%,$(dir $@)) && wine $(BIN)/cl.exe /nologo /c $(OPT) $(out) '.\$*.cpp' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

build/obj/%.obj: build/tree
	@mkdir -p $(dir $@)
	@cd $(TREE) && wine $(BIN)/cl.exe /nologo /c $(OPT) $(out) '$(call win,/projects/cod2src/$(filter $*.%,$(SRCS)))' > $(CURDIR)/$@.log 2>&1 || (cat $(CURDIR)/$@.log; false)

# dialogs and menus are in src/EffectsEd/EffectsEd.rc; the pictures come from your own retail exe
build/res/effectsed.res: src/EffectsEd/EffectsEd.rc
	@python3 build/images.py build/retail.exe build/res
	@cp $< build/res/
	@cd build/res && wine $(BIN)/rc.exe /fo effectsed.res EffectsEd.rc > rc.log 2>&1 || (cat rc.log; false)

build/EffectsCore.lib: $(call obj,$(CORE))
	@rm -f $@
	@wine $(BIN)/lib.exe /NOLOGO /OUT:$@ $^ > build/lib.log 2>&1 || (cat build/lib.log; false)

LFLAGS := /NOLOGO /SUBSYSTEM:WINDOWS,4.0 /FIXED /BASE:0x400000 /DEBUG \
	/PDB:e:\projects\cod2src\EffectsEd\Release\EffectsEd.pdb /DELAYLOAD:OLEACC.dll /INCREMENTAL:NO \
	/NODEFAULTLIB:libc.lib /OUT:$(OUT) /MAP:build/CoD2_EffectsEd.map

$(OUT): $(OBJS) build/EffectsCore.lib build/res/effectsed.res Makefile
	@rm -f $@ $(TREE)/EffectsEd/Release/EffectsEd.pdb
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) build/res/effectsed.res winmm.lib build/EffectsCore.lib \
		delayimp.lib nafxcw.lib libcmt.lib > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
