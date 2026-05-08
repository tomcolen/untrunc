#-------------------------------------------------
#  Untrunc GUI — Qt Widgets front-end
#  Build:  cd gui && qmake untrunc_gui.pro && make -j4
#-------------------------------------------------

QT += core gui widgets
CONFIG += c++17
CONFIG -= app_bundle

TARGET   = untrunc-gui
TEMPLATE = app

QMAKE_MACOSX_DEPLOYMENT_TARGET = 15.0
QMAKE_CXXFLAGS += -std=c++17

# ── FFmpeg (system, via pkg-config) ─────────────────────────────────────────
FFMPEG_CFLAGS = $$system(pkg-config --cflags libavcodec libavformat libavutil)
FFMPEG_LIBS   = $$system(pkg-config --libs   libavcodec libavformat libavutil)

QMAKE_CXXFLAGS += $$FFMPEG_CFLAGS
LIBS           += $$FFMPEG_LIBS -lbz2

DEFINES += _FILE_OFFSET_BITS=64 NDEBUG

# ── Include paths ────────────────────────────────────────────────────────────
INCLUDEPATH += .. /usr/local/include

# ── GUI-specific sources ─────────────────────────────────────────────────────
SOURCES += \
    gui_main.cpp     \
    mainwindow.cpp   \
    worker.cpp

HEADERS += \
    mainwindow.h    \
    worker.h        \
    logstreambuf.h

# ── Shared core sources (no main.cpp) ────────────────────────────────────────
SOURCES += \
    ../atom.cpp         \
    ../mp4.cpp          \
    ../file.cpp         \
    ../track.cpp        \
    ../log.cpp          \
    ../codec.cpp        \
    ../codec_rtp.cpp    \
    ../codec_avc1.cpp   \
    ../codec_mp4a.cpp   \
    ../codec_pcm.cpp    \
    ../codec_mbex.cpp   \
    ../codec_alac.cpp   \
    ../codecstats.cpp   \
    ../codec_unknown.cpp\
    ../codec_text.cpp   \
    ../codec_tmcd.cpp   \
    ../codec_fdsc.cpp   \
    ../codec_apch.cpp   \
    ../codec_mijd.cpp   \
    ../codec_hev1.cpp   \
    ../codec_mp4v.cpp   \
    ../codec_gpmd.cpp   \
    ../codec_camm.cpp

HEADERS += \
    ../atom.h               \
    ../mp4.h                \
    ../file.h               \
    ../track.h              \
    ../AP_AtomDefinitions.h \
    ../log.h                \
    ../codec.h              \
    ../avlog.h              \
    ../codecstats.h
