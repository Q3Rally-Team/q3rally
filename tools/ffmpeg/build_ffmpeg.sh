#!/bin/sh
# Builds the lean ffmpeg that comes with the game (tools/ffmpeg/ in every
# package) for the demo archive's video export (engine/code/client/cl_export.c).
#
#   tools/ffmpeg/build_ffmpeg.sh TARGET OUTPUT [WORK]
#
# TARGET is a release target (windows-x86_64, windows-x86, linux-x86_64,
# linux-x86, macos-x86_64, macos-arm64). OUTPUT receives ffmpeg(.exe), the
# licences and README.txt (the folder that goes to tools/ffmpeg/) and, next to
# it, ffmpeg-source.tar.gz: the exact sources and this script (GPL). WORK holds
# the sources and the build (default: a temporary folder).
#
# Only what the export uses is built: raw BGR frames from a pipe and a WAV in,
# H.264 (x264) or MPEG-4 video, AAC sound, MP4 out; the vflip and scale
# filters. ffmpeg is built with --enable-gpl for x264, which is fine for a GPL
# game; the sources are shipped alongside (see docs/releasing.md).
#
# Windows: run in an MSYS2 MINGW32/MINGW64 shell (gcc, nasm). CROSS=x86_64-w64-mingw32
# cross-compiles from Linux. Linux x86: gcc-multilib. Needs git, make, nasm
# (x86 targets), pkg-config.
set -eu

FFMPEG_TAG=n9.0.3
FFMPEG_COMMIT=76c070aa057b590b75343e848f8b98b03c496572
X264_COMMIT=31e19f92f00c7003fa115047ce50978bc98c3a0d
FFMPEG_GIT=https://github.com/FFmpeg/FFmpeg.git
X264_GIT=https://github.com/mirror/x264.git

if [ $# -lt 2 ]; then
	sed -n '2,20p' "$0" | sed 's/^# \{0,1\}//'
	exit 2
fi
TARGET=$1
OUT=$(mkdir -p "$2" && cd "$2" && pwd)
SCRIPT=$(cd "$(dirname "$0")" && pwd)/$(basename "$0")
if [ $# -ge 3 ]; then
	WORK=$(mkdir -p "$3" && cd "$3" && pwd)
else
	WORK=$(mktemp -d)
fi
JOBS=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)

EXE=
X264_HOST=
FF_TARGET=
CFLAGS_EXTRA=
LDFLAGS_EXTRA=
case "$TARGET" in
windows-x86_64|windows-x86)
	EXE=.exe
	if [ -n "${CROSS:-}" ]; then
		X264_HOST="--host=$CROSS --cross-prefix=$CROSS-"
		FF_TARGET="--enable-cross-compile --cross-prefix=$CROSS- --target-os=mingw32"
		[ "$TARGET" = windows-x86 ] && FF_TARGET="$FF_TARGET --arch=x86_32" || FF_TARGET="$FF_TARGET --arch=x86_64"
	elif [ "$TARGET" = windows-x86 ]; then
		# MSYS2 MINGW32 on a 64-bit Windows: uname says x86_64, the compiler is i686
		X264_HOST="--host=i686-w64-mingw32"
		FF_TARGET="--arch=x86_32 --target-os=mingw32"
	fi
	# no MinGW runtime DLLs next to it
	LDFLAGS_EXTRA="-static -static-libgcc"
	;;
linux-x86_64)
	;;
linux-x86)
	X264_HOST="--host=i686-pc-linux-gnu"
	FF_TARGET="--arch=x86_32 --target-os=linux --enable-cross-compile"
	CFLAGS_EXTRA="-m32"
	LDFLAGS_EXTRA="-m32"
	export CC="gcc -m32"
	;;
macos-x86_64|macos-arm64)
	: "${MACOSX_DEPLOYMENT_TARGET:=11.0}"
	export MACOSX_DEPLOYMENT_TARGET
	CFLAGS_EXTRA="-mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET"
	LDFLAGS_EXTRA="-mmacosx-version-min=$MACOSX_DEPLOYMENT_TARGET"
	;;
*)
	echo "Unsupported target: $TARGET" >&2
	exit 2
	;;
esac

fetch() {	# folder url commit [tag]
	if [ ! -d "$WORK/$1/.git" ]; then
		git init -q "$WORK/$1"
		git -C "$WORK/$1" remote add origin "$2"
	fi
	if [ "$(git -C "$WORK/$1" rev-parse -q --verify HEAD 2>/dev/null)" != "$3" ]; then
		git -C "$WORK/$1" fetch -q --depth 1 origin "$3" 2>/dev/null ||
			git -C "$WORK/$1" fetch -q --depth 1 origin "refs/tags/$4"
		git -C "$WORK/$1" checkout -q --detach FETCH_HEAD
	fi
	if [ "$(git -C "$WORK/$1" rev-parse HEAD)" != "$3" ]; then
		echo "$1: expected commit $3" >&2
		exit 1
	fi
}

fetch x264 "$X264_GIT" "$X264_COMMIT" stable
fetch ffmpeg "$FFMPEG_GIT" "$FFMPEG_COMMIT" "$FFMPEG_TAG"

PREFIX="$WORK/prefix-$TARGET"
rm -rf "$WORK/build-x264-$TARGET" "$WORK/build-ffmpeg-$TARGET" "$PREFIX"
mkdir -p "$WORK/build-x264-$TARGET" "$WORK/build-ffmpeg-$TARGET"

echo "== x264 ($TARGET)"
cd "$WORK/build-x264-$TARGET"
# shellcheck disable=SC2086
"$WORK/x264/configure" --prefix="$PREFIX" --enable-static --disable-cli --enable-pic \
	--disable-opencl --disable-lavf --disable-swscale --disable-ffms --disable-gpac --disable-lsmash \
	--bit-depth=8 --chroma-format=420 $X264_HOST \
	--extra-cflags="$CFLAGS_EXTRA" --extra-ldflags="$LDFLAGS_EXTRA" > configure.log ||
	{ cat configure.log >&2; tail -40 config.log >&2 || true; exit 1; }
make -j"$JOBS" > make.log
make install-lib-static > install.log

echo "== ffmpeg ($TARGET)"
cd "$WORK/build-ffmpeg-$TARGET"
FF_OPTIONS="--disable-everything --disable-autodetect --disable-doc --disable-debug --disable-network
 --disable-ffplay --disable-ffprobe --disable-avdevice
 --enable-gpl --enable-libx264 --enable-static --disable-shared
 --enable-avcodec --enable-avformat --enable-avfilter --enable-swscale --enable-swresample
 --enable-protocol=file,pipe,fd
 --enable-demuxer=rawvideo,wav,mov
 --enable-decoder=rawvideo,pcm_s16le,h264,mpeg4,aac
 --enable-encoder=libx264,mpeg4,aac
 --enable-parser=h264,mpeg4video,aac
 --enable-muxer=mp4
 --enable-filter=vflip,scale,format,null,anull,aresample,aformat,copy
 --pkg-config=pkg-config --pkg-config-flags=--static"
# shellcheck disable=SC2086
PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" "$WORK/ffmpeg/configure" $FF_OPTIONS $FF_TARGET \
	--extra-cflags="-I$PREFIX/include $CFLAGS_EXTRA" --extra-ldflags="-L$PREFIX/lib $LDFLAGS_EXTRA" \
	${CC:+--cc="$CC"} > configure.log || { tail -5 configure.log >&2; tail -30 ffbuild/config.log >&2 || true; exit 1; }
make -j"$JOBS" > make.log

rm -f "$OUT/ffmpeg" "$OUT/ffmpeg.exe"
cp "ffmpeg$EXE" "$OUT/ffmpeg$EXE"
case "$TARGET" in
windows-*) "${CROSS:+$CROSS-}strip" "$OUT/ffmpeg$EXE" ;;
macos-*) strip -x "$OUT/ffmpeg$EXE" ;;
*) strip "$OUT/ffmpeg$EXE" ;;
esac
cp "$WORK/ffmpeg/COPYING.GPLv2" "$OUT/COPYING-ffmpeg.txt"
cp "$WORK/ffmpeg/LICENSE.md" "$OUT/LICENSE-ffmpeg.md"
cp "$WORK/x264/COPYING" "$OUT/COPYING-x264.txt"
cat > "$OUT/README.txt" <<EOF
ffmpeg for the video export of the demo archive (Export video).

The game uses it on its own; you do not need to start it. To use another
ffmpeg, set cl_videoEncoder to its path in the game console.

FFmpeg $FFMPEG_TAG ($FFMPEG_COMMIT), $FFMPEG_GIT
x264 ($X264_COMMIT), $X264_GIT
Built for $TARGET with tools/ffmpeg/build_ffmpeg.sh from the Q3Rally source
(only the parts the export uses, with x264). FFmpeg is built with
--enable-gpl and is licensed under the GNU GPL version 2 or later
(COPYING-ffmpeg.txt, LICENSE-ffmpeg.md); x264 under the GNU GPL version 2 or
later (COPYING-x264.txt).

The complete source code of this build (ffmpeg-source.tar.gz: FFmpeg, x264
and the build script) is published with every Q3Rally release:
https://github.com/Q3Rally-Team/q3rally/releases
EOF

# the corresponding source: exactly these commits and the build script
SRC="$WORK/source"
rm -rf "$SRC"
mkdir -p "$SRC/q3rally-ffmpeg-source"
git -C "$WORK/ffmpeg" archive --prefix="ffmpeg/" HEAD | tar -x -C "$SRC/q3rally-ffmpeg-source"
git -C "$WORK/x264" archive --prefix="x264/" HEAD | tar -x -C "$SRC/q3rally-ffmpeg-source"
cp "$SCRIPT" "$SRC/q3rally-ffmpeg-source/build_ffmpeg.sh"
cp "$OUT/README.txt" "$SRC/q3rally-ffmpeg-source/README.txt"
(cd "$SRC" && tar -c q3rally-ffmpeg-source | gzip -9n > "$OUT/../ffmpeg-source.tar.gz")

ls -l "$OUT"
"$OUT/ffmpeg$EXE" -hide_banner -version 2>/dev/null | head -1 || true
