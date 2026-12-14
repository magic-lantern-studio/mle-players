# The Rehearsal Player for the Qt Runtime Engine, with the Qt variant of the
# Inventor stage. Build and install the Magic Lantern core libraries, the Qt
# builds of mle-core-mlert, mle-parts, mle-atk and mle-loaders before it.

QT += widgets opengl

TARGET = player

CONFIG += c++11 console
CONFIG -= app_bundle

# The following define makes your compiler emit warnings if you use
# any feature of Qt which as been marked deprecated (the exact warnings
# depend on your compiler). Please consult the documentation of the
# deprecated API in order to know how to port your code away from it.
DEFINES += QT_DEPRECATED_WARNINGS

# You can also make your code fail to compile if you use deprecated APIs.
# In order to do so, uncomment the following line.
# You can also select to disable deprecated APIs only up to a certain version of Qt.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

DEFINES += \
    MLE_QT \
    MLE_SOQT \
    MLE_REHEARSAL \
    MLE_DIGITAL_WORKPRINT \
    MLE_NOT_UTIL_DLL \
    MLE_NOT_MATH_DLL \
    MLE_NOT_DWP_DLL \
    MLE_NOT_RUNTIME_DLL \
    MLE_NOT_IVSTAGE_DLL

# The libraries and parts that the Debug player links are named with a "d".
CONFIG(debug, debug|release) {
    DEFINES += MLE_DEBUG
    LIB_SUFFIX = d
}

# MLE_ROOT, /opt/MagicLantern if not set, has the other libraries and takes
# the install.
MLE_ROOT = $$(MLE_ROOT)
isEmpty(MLE_ROOT): MLE_ROOT = /opt/MagicLantern

INCLUDEPATH += \
    $$PWD/../../../include \
    $$MLE_ROOT/include \
    /usr/local/include

SOURCES += \
    $$PWD/../../../src/main.cxx \
    $$PWD/../../../src/title.cxx

PARTS_LIB_DIR = $$MLE_ROOT/lib/rehearsal

LIBS += \
    -L$$PARTS_LIB_DIR -lmlert$$LIB_SUFFIX -lmleatk$$LIB_SUFFIX -lmlloaders$$LIB_SUFFIX \
    -L$$MLE_ROOT/lib -ldwp$$LIB_SUFFIX -lmlmath$$LIB_SUFFIX -lmlutil$$LIB_SUFFIX

# The parts are linked by file name, and kept although the player refers to
# none of their symbols: they register their classes when they are loaded.
PARTS = Mle3dRole Mle3dColorMapMediaRef Mle3dModelMediaRef \
    Mle3dTextureMapMediaRef Mle3dSet MleIvStage Mle2dRole Mle2dSet
unix:!macx: LIBS += -Wl,--no-as-needed
for(part, PARTS): LIBS += -l:$${part}$${LIB_SUFFIX}.so

LIBS += -L/usr/local/lib -lSoQt -lCoin -lfreeimage

unix: QMAKE_RPATHDIR += $$PARTS_LIB_DIR $$MLE_ROOT/lib /usr/local/lib

# Default rules for deployment, into MLE_ROOT.
unix {
    target.path = $$MLE_ROOT/bin/rehearsal
    INSTALLS += target
}
