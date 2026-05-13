QT += widgets svg xml

TARGET = VectorQt
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

CONFIG += c++17

# 源文件
SOURCES += \
    src/ui/main.cpp \
    src/ui/mainwindow.cpp \
    src/ui/drawingscene.cpp \
    src/ui/drawingview.cpp \
    src/ui/effect-manager.cpp \
    src/ui/selection-manager.cpp \
    src/ui/path-operations-manager.cpp \
    src/ui/command-manager.cpp \
    src/ui/snap-manager.cpp \
    src/core/toolbase.cpp \
    src/core/vectorflow.cpp \
    src/core/drawing-document.cpp \
    src/core/drawing-canvas.cpp \
    src/core/drawing-shape.cpp \
    src/core/drawing-group.cpp \
    src/core/drawing-layer.cpp \
    src/core/drawing-throttle.cpp \
    src/core/brush-engine.cpp \
    src/core/memory-manager.cpp \
    src/core/smart-render-manager.cpp \
    src/core/performance-monitor.cpp \
    src/ui/colorpalette.cpp \
    src/ui/cursor-manager.cpp \
    src/core/layer-manager.cpp \
    src/core/patheditor.cpp \
    src/core/object-tree-item.cpp \
    src/core/object-tree-model.cpp \
    src/ui/object-tree-view.cpp \
    src/ui/ruler.cpp \
    src/ui/scrollable-toolbar.cpp \
    src/core/svghandler.cpp \
    src/core/svgstreamhandler.cpp \
    src/core/svgtransformmanager.cpp \
    src/core/svgcolorparser.cpp \
    src/core/svglengthparser.cpp \
    src/core/fastpathparser.cpp \
    src/core/svgelementcollector.cpp \
    src/tools/tool-state-manager.cpp \
    src/tools/tool-manager.cpp \
    src/ui/shortcut-manager.cpp \
    src/tools/drawing-tool-bezier.cpp \
    src/tools/drawing-tool-brush.cpp \
    src/tools/drawing-tool-eraser.cpp \
    src/tools/drawing-tool-fill.cpp \
    src/tools/drawing-tool-gradient-fill.cpp \
    src/tools/drawing-tool-pen.cpp \
    src/tools/drawing-tool-line.cpp \
    src/tools/drawing-tool-text.cpp \
    src/tools/drawing-tool-polyline.cpp \
    src/tools/drawing-tool-polygon.cpp \
    src/tools/drawing-tool-node-edit.cpp \
    src/tools/drawing-tool-outline-preview.cpp \
    src/ui/propertypanel.cpp \
    src/ui/tabbed-property-panel.cpp \
    src/ui/layer-panel.cpp \
    src/ui/tools-panel.cpp \
    src/ui/page-settings-panel.cpp \
    src/ui/performance-panel-tab.cpp \
    src/tools/transform-handle.cpp \
    src/tools/handle-item.cpp \
    src/tools/handle-icons.cpp \
    src/tools/node-handle-manager.cpp

# 头文件
HEADERS += \
    src/ui/mainwindow.h \
    src/ui/drawingscene.h \
    src/ui/drawingview.h \
    src/ui/effect-manager.h \
    src/ui/selection-manager.h \
    src/ui/path-operations-manager.h \
    src/ui/command-manager.h \
    src/ui/snap-manager.h \
    src/core/toolbase.h \
    src/core/vectorflow.h \
    src/core/drawing-document.h \
    src/core/drawing-canvas.h \
    src/core/drawing-shape.h \
    src/core/drawing-group.h \
    src/core/drawing-layer.h \
    src/core/drawing-throttle.h \
    src/core/brush-engine.h \
    src/core/memory-manager.h \
    src/core/smart-render-manager.h \
    src/core/performance-monitor.h \
    src/ui/colorpalette.h \
    src/ui/cursor-manager.h \
    src/core/layer-manager.h \
    src/core/patheditor.h \
    src/core/object-tree-item.h \
    src/core/object-tree-model.h \
    src/ui/object-tree-view.h \
    src/ui/ruler.h \
    src/ui/scrollable-toolbar.h \
    src/core/svghandler.h \
    src/core/svgstreamhandler.h \
    src/core/svgtransformmanager.h \
    src/core/svgcolorparser.h \
    src/core/svglengthparser.h \
    src/core/fastpathparser.h \
    src/core/svgelementcollector.h \
    src/tools/tool-state-manager.h \
    src/tools/tool-manager.h \
    src/ui/shortcut-manager.h \
    src/tools/drawing-tool-bezier.h \
    src/tools/drawing-tool-brush.h \
    src/tools/drawing-tool-eraser.h \
    src/tools/drawing-tool-fill.h \
    src/tools/drawing-tool-gradient-fill.h \
    src/tools/drawing-tool-pen.h \
    src/tools/drawing-tool-line.h \
    src/tools/drawing-tool-text.h \
    src/tools/drawing-tool-polyline.h \
    src/tools/drawing-tool-polygon.h \
    src/tools/drawing-tool-node-edit.h \
    src/tools/drawing-tool-outline-preview.h \
    src/ui/propertypanel.h \
    src/ui/tabbed-property-panel.h \
    src/ui/layer-panel.h \
    src/ui/tools-panel.h \
    src/ui/page-settings-panel.h \
    src/ui/performance-panel-tab.h \
    src/tools/transform-handle.h \
    src/tools/handle-item.h \
    src/tools/handle-icons.h \
    src/tools/handle-types.h \
    src/tools/node-handle-manager.h \
    src/tools/transform-components.h

# 资源文件
RESOURCES += \
    icons.qrc

# 翻译文件
TRANSLATIONS += \
    translations/vectorqt_zh_CN.ts \
    translations/vectorqt_en.ts

# 包含目录
INCLUDEPATH += $$PWD

# 编译器选项
QMAKE_CXXFLAGS += -Wall

win32{
    QMAKE_CXXFLAGS += /MP /utf-8
}

# 调试模式
CONFIG(debug, debug|release) {
    DEFINES += DEBUG
}
