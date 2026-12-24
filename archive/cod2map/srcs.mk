# every compiled file in link order (the order retail places them in)
SRCS := \
	cod2map/aabbtree.cpp \
	src/universal/assertive.cpp \
	cod2map/brush.c \
	cod2map/bsp.c \
	common/bspfile.c \
	libs/cmdlib/cmdlib.cpp \
	cod2map/collision.cpp \
	common/collvec.cpp \
	src/universal/com_memory.cpp \
	cod2map/facebsp.c \
	cod2map/leakfile.c \
	cod2map/lightmaps.c \
	cod2map/map.c \
	common/mapfile.cpp \
	cod2map/materials.cpp \
	cod2map/mesh.c \
	cod2map/mutex.c \
	cod2map/patch.c \
	common/polylib.c \
	cod2map/portals.c \
	cod2map/prtfile.c \
	cod2map/shadows.cpp \
	cod2map/shadows_midpoint.cpp \
	cod2map/surface.c \
	src/universal/surfaceflags.cpp \
	src/universal/tangentspace.cpp \
	common/targetplatform.cpp \
	common/texturevecs.cpp \
	cod2map/threads.c \
	cod2map/tree.c \
	cod2map/tris.cpp \
	cod2map/tris_coalesce.cpp \
	cod2map/tris_gridtree.cpp \
	cod2map/tris_mergeconcave.cpp \
	cod2map/tris_mergeverts.cpp \
	cod2map/tris_tesselate.cpp \
	cod2map/tris_tjunc.cpp \
	cod2map/vis.c \
	cod2map/flow.c \
	cod2map/writebsp.c \
	src/universal/com_files.cpp \
	src/universal/com_math.cpp \
	src/universal/com_shared.cpp \
	src/universal/dvar.cpp \
	src/universal/q_parse.cpp \
	src/universal/q_shared.cpp \
	src/universal/win_common.cpp \
	src/universal/win_threads.cpp \
	unknown/before_adler32_1.cpp \
	unknown/before_adler32_2.cpp \
	unknown/before_adler32.c \
	src/zlib/adler32.c \
	src/zlib/compress.c \
	src/zlib/deflate.c \
	src/zlib/infblock.c \
	src/zlib/infcodes.c \
	src/zlib/inffast.c \
	src/zlib/inflate.c \
	src/zlib/inftrees.c \
	src/zlib/infutil.c \
	src/zlib/trees.c \
	src/zlib/uncompr.c \
	src/zlib/unzip.c \
	src/zlib/zutil.c \
	common/initfilesystem.cpp

# per-file flags; everything else: /O2 /Oy- /GS /MT /Z7
# zlib: /Za (ANSI mode) is ours; it makes inflate_blocks keep the retail register order; the real zlib flags are unknown
build/obj/src/universal/assertive.obj: OPT := /O2 /Oy- /GS /MT /EHs /Z7
build/obj/cod2map/mutex.obj: OPT := /O2 /GS /MT /Z7
build/obj/cod2map/threads.obj: OPT := /O2 /GS /MT /Z7
build/obj/src/zlib/adler32.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/compress.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/deflate.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/infblock.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/infcodes.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/inffast.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/inflate.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/inftrees.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/infutil.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/trees.obj: OPT := /O2 /GS /MT /Za /Z7
build/obj/src/zlib/uncompr.obj: OPT := /O2 /GS /MT /Za /Z7
