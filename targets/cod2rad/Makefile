# cod2rad.exe 1.0 (the light compiler of the Call of Duty 2 mod tools), built with Visual C++ .NET 2003
# (cl 13.10.3077, link 7.10), plain /O2 objects (no /GL) and the static C runtime.
#
#   make toolchain  build the compiler image (same image as ../cod2radiant, see README.md)
#   make            build/cod2rad.exe
#   make check      build + compare with ANCHOR (your own copy of the retail exe)

IMAGE  := cod2-radiant-msvc71
OUT    := build/cod2rad.exe
ANCHOR ?= cod2rad.exe
# values recorded in the retail exe: link time, PDB GUID (exe byte order) and number of links over one PDB
LINK_TIME := 2006-01-14 02:48:04
PDB_GUID  := f22da1ee85e86145afaff509eacbc7a0
PDB_AGE   := 5

ifndef IN_IMAGE

$(OUT) all:
	@python3 ../../tools/stage.py $(CURDIR)
	@mkdir -p build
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

include srcs.mk
OBJS := $(patsubst %,build/obj/%.obj,$(basename $(SRCS)))

OPT    := /O2 /GS /G7 /MT
BIN    := /opt/msvc710/Vc7/bin
CFLAGS  = /nologo /c /showIncludes /W0 $(OPT) /DCOD2RAD
win     = $(subst /,\,$(1))
out     = '/Fo$(call win,Z:$(CURDIR)/$@)'

# __FILE__ in the asserts records the retail paths: every file is compiled from e:\projects\cod2src\cod2rad,
# its own files as .\X.cpp, the rest as \projects\cod2src\<path>
TREE := build/edrive/projects/cod2src

build/tree:
	@mkdir -p $(dir $(TREE)) build/cod2src/cod2rad/Release
	@ln -sfn ../../cod2src $(TREE)
	@touch $@

$(OBJS): build/tree Makefile srcs.mk
$(foreach s,$(SRCS),$(eval build/obj/$(basename $s).obj: build/cod2src/$s))

# header dependencies from /showIncludes (system headers skipped)
deps = awk -v obj=$@ -v dir=$(DIR) -f build/deps.awk build/files.lst $@.log > $@.d
DIR := build/cod2src/cod2rad

-include $(OBJS:=.d)

# the container is new each time, so drive E: is set on every run
E := $(shell ln -sfn $(CURDIR)/build/edrive $$HOME/.wine/dosdevices/e:)

# cl's output goes to a file: helpers of wine outlive it and would keep a pipe open
build/obj/cod2rad/%.obj:
	@mkdir -p $(dir $@)
	@cd $(TREE)/cod2rad && wine $(BIN)/cl.exe $(CFLAGS) $(out) .\\$(notdir $(filter cod2rad/$*.%,$(SRCS))) > $(CURDIR)/$@.log 2>&1 || (grep -v including $(CURDIR)/$@.log; false)
	@$(deps)

build/obj/%.obj:
	@mkdir -p $(dir $@)
	@cd $(TREE)/cod2rad && wine $(BIN)/cl.exe $(CFLAGS) $(out) '$(call win,/projects/cod2src/$(filter $*.%,$(SRCS)))' > $(CURDIR)/$@.log 2>&1 || (grep -v including $(CURDIR)/$@.log; false)
	@$(deps)

LFLAGS := /NOLOGO /SUBSYSTEM:CONSOLE,4.0 /FIXED /BASE:0x400000 /LARGEADDRESSAWARE /DEBUG \
	/PDB:e:\projects\cod2src\cod2rad\Release\cod2rad.pdb /OPT:REF /OPT:ICF /OUT:$(OUT) /MAP:build/cod2rad.map

$(OUT): $(OBJS) Makefile
	@rm -f $@ $(TREE)/cod2rad/Release/cod2rad.pdb
	@printf '%s\n' $(subst \,\\,$(LFLAGS)) $(OBJS) winmm.lib kernel32.lib user32.lib gdi32.lib > build/link.rsp
	@export FAKETIME='$(LINK_TIME)' FAKETIME_DONT_FAKE_MONOTONIC=1 GUIDPIN=$(PDB_GUID) \
		LD_PRELOAD="$(firstword $(wildcard /usr/lib/*/faketime/libfaketime.so.1)) $(CURDIR)/build/guidpin.so"; \
	for i in $$(seq $(PDB_AGE)); do wine $(BIN)/link.exe @build/link.rsp > build/link.log 2>&1; done
	@! grep -E 'LNK2001|LNK2019|error' build/link.log

endif
