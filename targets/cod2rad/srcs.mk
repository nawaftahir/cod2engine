# every compiled file in link order (the order retail places them in)
SRCS := \
	cod2map/aabbtree.cpp \
	common/bspfile.c \
	libs/cmdlib/cmdlib.cpp \
	cod2rad/cmdline.cpp \
	cod2rad/cod2rad.cpp \
	common/collvec.cpp \
	cod2rad/compile.cpp \
	cod2rad/geometry.cpp \
	cod2rad/groundlight.cpp \
	cod2rad/harmonics.cpp \
	cod2rad/lightgrid.cpp \
	cod2rad/lighting.cpp \
	cod2rad/lightmap_bleed.cpp \
	src/universal/linearmapping.cpp \
	cod2rad/mapio.cpp \
	cod2map/materials.cpp \
	cod2rad/modelcollision.cpp \
	cod2rad/pointlights.cpp \
	cod2rad/poly2d.cpp \
	cod2rad/polyfile.cpp \
	cod2rad/print.cpp \
	common/targetplatform.cpp \
	common/threads.cpp \
	src/qcommon/cm_tracebox.cpp \
	src/xanim/dobj.cpp \
	src/gfx_d3d/r_xsurface_load_obj.cpp \
	src/script/scr_memorytree.cpp \
	src/script/scr_stringlist.cpp \
	src/xanim/xmodel.cpp \
	src/xanim/xmodel_load_obj.cpp \
	src/xanim/xmodel_utils.cpp \
	src/universal/assertive.cpp \
	src/universal/com_files.cpp \
	src/universal/com_math.cpp \
	src/universal/com_memory.cpp \
	src/universal/com_shared.cpp \
	src/universal/dvar.cpp \
	src/universal/q_parse.cpp \
	src/universal/q_shared.cpp \
	src/win32/win_common.cpp \
	src/zlib/adler32.c \
	src/zlib/deflate.c \
	src/zlib/infblock.c \
	src/zlib/infcodes.c \
	src/zlib/inffast.c \
	src/zlib/inflate.c \
	src/zlib/inftrees.c \
	src/zlib/infutil.c \
	src/zlib/trees.c \
	src/zlib/unzip.c \
	src/zlib/zutil.c \
	src/zlib/compress.c \
	src/zlib/uncompr.c \
	src/gfx_d3d/r_image_wavelet.cpp \
	src/gfx_d3d/r_imagedecode.cpp \
	src/gfx_d3d/r_light_load_obj.cpp \
	src/gfx_d3d/r_xsurface.cpp \
	src/universal/win_threads.cpp

# per-file flags; everything else: /O2 /GS /G7 /MT, frame pointers come from assertive.h
build/obj/cod2rad/modelcollision.obj: OPT += /Zi
build/obj/src/universal/assertive.obj: OPT += /EHs
# these do not include it
build/obj/common/bspfile.obj build/obj/common/threads.obj build/obj/cod2rad/UNNAMED_tables.obj build/obj/src/zlib/unzip.obj build/obj/src/zlib/zutil.obj: OPT += /Oy-
