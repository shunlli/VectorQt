#ifndef DRAWING_SHAPE_H
#define DRAWING_SHAPE_H

#include <QGraphicsItem>
#include <QTransform>
#include <QGraphicsBlurEffect>
#include <QGraphicsDropShadowEffect>
#include <QPen>
#include <QBrush>
#include <QPointF>
#include <QRectF>
#include <QPainterPath>
#include <QGraphicsSceneMouseEvent>
#include <QFont>
#include <QUndoCommand>
#include <QDomElement>
#include <QVariant>
#include <memory>
#include <qmath.h>
#include "smart-render-manager.h"

// Marker渲染数据结构
struct MarkerData
{
    enum Type { None, Path, Circle, Rect, Polygon };
    
    Type type = None;
    QVariantList params;  // 存储具体参数
    QColor fillColor = Qt::black;
    QColor strokeColor = Qt::transparent;
    qreal strokeWidth = 1.0;
    bool isValid = false;
    
    // Marker参考点和对齐信息
    qreal refX = 0.0;
    qreal refY = 0.0;
    qreal markerWidth = 3.0;
    qreal markerHeight = 3.0;
    QString orient = "auto";
    
    // 构造函数
    MarkerData() = default;
    MarkerData(Type t, const QVariantList& p, const QColor& fill, 
               const QColor& stroke, qreal width)
        : type(t), params(p), fillColor(fill), strokeColor(stroke), strokeWidth(width), isValid(true) {}
};

class DrawingDocument;

class SelectionIndicator;
class DrawingScene;
class DrawingPath;

// 添加EditHandle的前向声明以避免循环包含
class EditHandle;

/**
 * 通用节点信息结构 - 适用于所有图形类型
 */
struct NodeInfo
{
    enum NodeType
    {
        Corner,       // 折线顶点/尖角节点
        Curve,        // 曲线节点
        Smooth,       // 平滑节点
        Symmetric,    // 对称节点
        Start,        // 起点
        End,          // 终点
        SizeControl,  // 尺寸控制点
        AngleControl, // 角度控制点
        RadiusControl // 半径/圆角控制点
    };

    QPointF position;   // 节点位置（本地坐标）
    NodeType type;      // 节点类型
    int elementIndex;   // 在路径元素中的索引
    bool hasControlIn;  // 是否有进入控制点
    bool hasControlOut; // 是否有离开控制点
    QPointF controlIn;  // 进入控制点位置
    QPointF controlOut; // 离开控制点位置
    bool isVisible;     // 是否可见

    NodeInfo() : type(Corner), elementIndex(-1), hasControlIn(false), hasControlOut(false), isVisible(true) {}

    // 智能节点类型识别 - 根据当前控制杆状态自动识别节点类型
    void detectAndUpdateNodeType();

    // 获取控制杆长度
    qreal getInControlLength() const;
    qreal getOutControlLength() const;

    // 获取控制杆角度（弧度）
    qreal getInControlAngle() const;
    qreal getOutControlAngle() const;

    // 智能转换节点类型
    void convertToNodeType(NodeType newType);

    // 对齐控制杆
    void alignControlArms(bool symmetric = false);

    // 处理单杆拖拽 - 根据节点类型智能调整另一个控制杆
    void handleSingleArmDrag(bool isInArm, const QPointF &newControlPos);

    // 调试信息输出
    void debugPrint() const;
};

/**
 * 贝塞尔曲线控制点编辑撤销命令
 */
class BezierControlPointCommand : public QUndoCommand
{
public:
    BezierControlPointCommand(DrawingScene *scene, DrawingPath *path, int pointIndex,
                              const QPointF &oldPos, const QPointF &newPos, QUndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    DrawingScene *m_scene;
    DrawingPath *m_path;
    int m_pointIndex;
    QPointF m_oldPos;
    QPointF m_newPos;
};

/**
 * 几何形状基类 - 参考Inkscape的SPShape设计
 * 负责管理几何数据、变换和渲染
 */
class DrawingShape : public QGraphicsItem
{
public:
    enum ShapeType
    {
        Rectangle,
        Ellipse,
        Path,
        Line,
        Polyline,
        Polygon,
        Text,
        Group
    };

public:
    DrawingShape(ShapeType type, QGraphicsItem *parent = nullptr);
    ~DrawingShape();

    // 对象ID管理
    QString id() const { return m_id; }
    void setId(const QString &id) { m_id = id; }
    static QString generateUniqueId();

    // 几何变换接口 - 直接使用QTransform
    virtual void applyTransform(const QTransform &transform, const QPointF &anchor = QPointF());
    QTransform transform() const { return m_transform; }

    // 锚点相关的变换方法
    void rotateAroundAnchor(double angle, const QPointF &center = QPointF());
    void scaleAroundAnchor(double sx, double sy, const QPointF &center = QPointF());
    void shearAroundAnchor(double sh, double sv, const QPointF &center = QPointF());

    // 获取本地边界框（未变换）
    virtual QRectF localBounds() const = 0;

    void updateShape() { prepareGeometryChange(); } // 更新形状（重新计算边界等）
    // QGraphicsItem重写
    int type() const override
    {
        if (m_type == Group)
        {
            return UserType + 1; // DrawingGroup类型
        }
        return UserType + 2; // 其他DrawingShape类型
    }

    // 几何属性
    QRectF boundingRect() const override;
    QPainterPath shape() const override;

    // 获取可用于布尔运算的路径（考虑变换）
    virtual QPainterPath transformedShape() const;

    // 视觉反馈和高亮支持
    virtual void highlightNode(int index) { Q_UNUSED(index); }
    virtual void highlightPath(const QPointF &point) { Q_UNUSED(point); }
    virtual void clearHighlights()
    {
        m_highlightedNode = -1;
        m_highlightedPath = false;
        smartUpdate();
    }

    // 获取节点在指定位置的索引
    virtual int findNodeAt(const QPointF &pos, qreal threshold = 5.0) const
    {
        Q_UNUSED(pos);
        Q_UNUSED(threshold);
        return -1;
    }
    virtual bool isPointOnPath(const QPointF &pos, qreal threshold = 5.0) const
    {
        Q_UNUSED(pos);
        Q_UNUSED(threshold);
        return false;
    }

    // 样式属性
    void setFillBrush(const QBrush &brush)
    {
        m_fillBrush = brush;
        smartUpdate();
        notifyObjectStateChanged();
    }
    QBrush fillBrush() const { return m_fillBrush; }

    void setStrokePen(const QPen &pen)
    {
        m_strokePen = pen;
        smartUpdate();
        notifyObjectStateChanged();
    }
    QPen strokePen() const { return m_strokePen; }

    // 填充规则（虚方法，子类可重写）
    virtual void setFillRule(Qt::FillRule rule) { Q_UNUSED(rule); }
    virtual Qt::FillRule fillRule() const { return Qt::OddEvenFill; }

    // 滤镜效果管理
    void setBlurEffect(qreal radius);
    void setDropShadowEffect(const QColor &color, qreal blurRadius, const QPointF &offset);
    void clearFilter();
    bool hasFilter() const;
    QGraphicsBlurEffect *blurEffect() const;
    QGraphicsDropShadowEffect *dropShadowEffect() const;

    // 网格对齐支持
    void setGridAlignmentEnabled(bool enabled) { m_gridAlignmentEnabled = enabled; }
    bool isGridAlignmentEnabled() const { return m_gridAlignmentEnabled; }

    // 文档关联
    void setDocument(DrawingDocument *doc) { m_document = doc; }
    DrawingDocument *document() const { return m_document; }

    // 形状类型
    ShapeType shapeType() const { return m_type; }

    // 手柄启用状态控制（已弃用，保留接口兼容性）
    void setEditHandlesEnabled(bool enabled) { Q_UNUSED(enabled); }
    bool isEditHandlesEnabled() const { return false; }

    // 选择边框显示控制
    void setShowSelectionIndicator(bool show)
    {
        m_showSelectionIndicator = show;
        smartUpdate();
    }
    bool showSelectionIndicator() const { return m_showSelectionIndicator; }

    // 智能更新支持
    void smartUpdate();
    void smartUpdate(const QRectF &rect);

    // 节点编辑相关 - 为每个图形类提供编辑点接口
    virtual QVector<QPointF> getNodePoints() const { return QVector<QPointF>(); }
    virtual void setNodePoint(int index, const QPointF &pos)
    {
        Q_UNUSED(index);
        Q_UNUSED(pos);
    }
    virtual void updateFromNodePoints() {}
    virtual int getNodePointCount() const { return 0; }
    // 处理节点拖动时的位置约束
    virtual QPointF constrainNodePoint(int index, const QPointF &pos) const
    {
        Q_UNUSED(index);
        return pos;
    }
    // 开始拖动节点
    virtual void beginNodeDrag(int index) { Q_UNUSED(index); }
    // 结束拖动节点
    virtual void endNodeDrag(int index) { Q_UNUSED(index); }
    // 检查图形是否有可编辑的节点
    virtual bool hasEditableNodes() const { return getNodePointCount() > 0; }

    // 节点信息相关 - 获取详细的节点信息（包含类型、控制点等）
    virtual QVector<NodeInfo> getNodeInfo() const { return QVector<NodeInfo>(); }
    virtual void updateNodeInfo() {}

    // 通知状态变化
    void notifyObjectStateChanged();

    // 🌟 将变换烘焙到图形的内部几何结构中
    virtual void bakeTransform(const QTransform &transform);

    // 序列化接口 - 用于复制粘贴功能
    virtual QByteArray serialize() const;
    virtual void deserialize(const QByteArray &data);
    virtual DrawingShape *clone() const;

    // 渲染
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override;

    // 缓存优化
    void setupCacheMode();
    void updateCacheMode();

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant &value) override;

    // 鼠标事件处理（用于跟踪移动）
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

    // 子类需要实现的绘制方法（在本地坐标系中）
    virtual void paintShape(QPainter *painter) = 0;

    QString m_id; // 对象唯一标识符
    ShapeType m_type;
    QTransform m_transform; // 直接使用Qt的变换系统
    QBrush m_fillBrush;
    QPen m_strokePen;
    DrawingDocument *m_document = nullptr;

    // 编辑把手系统（已弃用）
    bool m_editHandlesEnabled = false;

    // 选择边框显示控制
    bool m_showSelectionIndicator = false;

    // 网格对齐
    bool m_gridAlignmentEnabled = false;

    // 避免递归吸附的标志
    bool m_applyingSnap = false;

    // 移动跟踪
    bool m_isMoving = false;
    bool m_transformStarted = false;
    QPointF m_moveStartPos;

    // 视觉反馈状态
    int m_highlightedNode = -1;
    bool m_highlightedPath = false;
};

// DrawingRectangle
/**
 * 矩形形状 - 支持affine变换
 */
class DrawingRectangle : public DrawingShape
{
public:
    explicit DrawingRectangle(QGraphicsItem *parent = nullptr);
    explicit DrawingRectangle(const QRectF &rect, QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    QPainterPath shape() const override;
    QPainterPath transformedShape() const override;

    // 矩形属性
    void setRectangle(const QRectF &rect);
    QRectF rectangle() const { return m_rect; }

    // 圆角半径
    void setCornerRadius(qreal radius);
    qreal cornerRadius() const { return m_cornerRadius; }

    // 参考../qdraw的比例控制方式
    void setCornerRadiusRatios(qreal ratioX, qreal ratioY)
    {
        m_fRatioX = ratioX;
        m_fRatioY = ratioY;
        // 更新实际的圆角半径
        m_cornerRadius = qMin(m_rect.width() * m_fRatioX, m_rect.height() * m_fRatioY);
        update(); // 直接赋值需要手动调用update()
    }
    qreal cornerRadiusRatioX() const { return m_fRatioX; }
    qreal cornerRadiusRatioY() const { return m_fRatioY; }

    // 编辑点相关 - 矩形的3个控制点（2个尺寸控制，1个圆角控制）
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override { return 3; }

    // 节点信息相关 - 矩形的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

    // 🌟 将变换烘焙到矩形的内部几何结构中
    void bakeTransform(const QTransform &transform) override;

protected:
    void paintShape(QPainter *painter) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QRectF m_rect;
    qreal m_cornerRadius = 0.0; // 圆角半径

    // 参考../qdraw的比例控制方式
    qreal m_fRatioX = 1 / 10.0; // 水平圆角比例（相对于宽度）
    qreal m_fRatioY = 1 / 3.0;  // 垂直圆角比例（相对于高度）

    // 用于流畅圆角编辑的临时变量
    qreal m_dragStartRatioX = 0.0; // 拖动开始时的水平比例
    qreal m_dragStartRatioY = 0.0; // 拖动开始时的垂直比例
    int m_dragMode = 0;            // 拖动模式：0=无，1=圆角控制
};

/**
 * 椭圆形状 - 支持affine变换
 */
class DrawingEllipse : public DrawingShape
{
public:
    explicit DrawingEllipse(QGraphicsItem *parent = nullptr);
    explicit DrawingEllipse(const QRectF &rect, QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    QPainterPath shape() const override;
    QPainterPath transformedShape() const override;

    // 椭圆属性
    void setEllipse(const QRectF &rect);
    QRectF ellipse() const { return m_rect; }

    // 椭圆弧度支持
    void setStartAngle(qreal angle);
    qreal startAngle() const { return m_startAngle; }
    void setSpanAngle(qreal angle);
    qreal spanAngle() const { return m_spanAngle; }

    // 编辑点相关 - 椭圆的控制点（尺寸控制点和角度控制点）
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override
    {
        // 基础2个尺寸控制点，如果不是完整椭圆则再加2个角度控制点
        return (m_spanAngle != 360) ? 4 : 2;
    }

    // 节点信息相关 - 椭圆的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

    // 🌟 将变换烘焙到椭圆的内部几何结构中
    void bakeTransform(const QTransform &transform) override;

protected:
    void paintShape(QPainter *painter) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QRectF m_rect;
    qreal m_startAngle = 40; // 开始角度（用于椭圆弧），与../qdraw一致
    qreal m_spanAngle = 400; // 跨度角度（用于椭圆弧），与../qdraw一致

    // 用于流畅角度编辑的临时变量
    qreal m_dragStartAngle = 0; // 拖动开始时的角度
    qreal m_dragStartSpan = 0;  // 拖动开始时的跨度
    int m_dragMode = 0;         // 拖动模式：0=无，1=起始角度，2=结束角度
};

/**
 * 路径形状 - 支持复杂路径和变换
 */
class DrawingPath : public DrawingShape
{
public:
    explicit DrawingPath(QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    QRectF localBoundsWithControlPoints() const; // 包含控制点的边界框
    void setPath(const QPainterPath &path);
    QPainterPath path() const { return m_path; }

    // 重写形状方法
    QPainterPath shape() const override;
    QPainterPath transformedShape() const override;

    // 控制点相关
    void setControlPoints(const QVector<QPointF> &points);
    QVector<QPointF> controlPoints() const { return m_controlPoints; }
    void updatePathFromControlPoints();

    // 控制点类型相关 - 用于保存原始路径元素信息
    void setControlPointTypes(const QVector<QPainterPath::ElementType> &types) { m_controlPointTypes = types; }
    QVector<QPainterPath::ElementType> controlPointTypes() const { return m_controlPointTypes; }

    // 控制点连线显示
    void setShowControlPolygon(bool show);
    bool showControlPolygon() const;

    // 填充规则相关
    void setFillRule(Qt::FillRule rule) override { 
        m_fillRule = rule;
        // 立即应用到路径上
        m_path.setFillRule(m_fillRule);
        update();
    }
    Qt::FillRule fillRule() const override { return m_fillRule; }

    // 节点信息相关 - 重写基类方法
    QVector<NodeInfo> getNodeInfo() const override;
    void updateNodeInfo() override; // 从路径元素更新节点信息

    // 智能节点类型检测 - 用于调试和验证
    void performSmartNodeTypeDetection();

    // 编辑点相关 - 路径的控制点
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    void updateFromNodePoints() override;
    int getNodePointCount() const override { return m_controlPoints.size(); }

    // 重写视觉反馈方法
    void highlightNode(int index) override;
    void highlightPath(const QPointF &point) override;
    void clearHighlights() override;
    int findNodeAt(const QPointF &pos, qreal threshold = 5.0) const override;
    bool isPointOnPath(const QPointF &pos, qreal threshold = 5.0) const override;

    // Marker相关
    void setMarker(const QString &markerId, const MarkerData &markerData, const QTransform &markerTransform);
    bool hasMarker() const { return !m_markers.isEmpty(); }
    QString markerId() const { return m_markers.isEmpty() ? QString() : m_markers.first().markerId; }
    
    // 多marker支持
    struct MarkerInfo {
        QString markerId;
        MarkerData markerData;
        QTransform markerTransform;
        QString position; // "start", "mid", "end"
    };
    
    void setMarker(const QString &markerId, const MarkerData &markerData, const QTransform &markerTransform, const QString &position = "end");
    const QList<MarkerInfo>& markers() const { return m_markers; }

protected:
    void paintShape(QPainter *painter) override;

    // 重写鼠标事件处理以支持控制点交互
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    // 控制点交互相关
    int findNearestControlPoint(const QPointF &scenePos) const;
    bool isPointNearControlPoint(const QPointF &scenePos, const QPointF &controlPoint, qreal threshold = 10.0) const;
    
    // 直接绘制marker（使用预解析的数据）
    void renderMarkerDirectly(QPainter *painter);
    
    // 获取marker的边界框
    static QRectF getMarkerBounds(const MarkerData &markerData);

    QPainterPath m_path;
    QVector<QPainterPath::Element> m_pathElements;          // 原始路径元素，保存曲线信息
    QVector<QPointF> m_controlPoints;                       // 控制点，用于编辑
    QVector<QPainterPath::ElementType> m_controlPointTypes; // 控制点类型
    QVector<NodeInfo> m_nodeInfo;                           // 节点信息，用于手柄系统
    
    // 填充规则
    Qt::FillRule m_fillRule;                                // 填充规则

    // Marker相关
    QString m_markerId; // 保留用于向后兼容
    MarkerData m_markerData;  // 保留用于向后兼容
    QTransform m_markerTransform; // 保留用于向后兼容
    QList<MarkerInfo> m_markers; // 多个marker列表
    bool m_showControlPolygon = false;        // 是否显示控制点连线
    int m_activeControlPoint = -1;            // 当前活动的控制点索引
    QPointF m_dragStartPos;                   // 拖动开始位置
    QVector<QPointF> m_originalControlPoints; // 原始控制点位置（用于撤销）
};

/**
 * 文本形状 - 支持SVG文本元素
 */
class DrawingText : public DrawingShape
{
public:
    explicit DrawingText(const QString &text = QString(), QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;

    // 文本属性
    void setText(const QString &text);
    QString text() const { return m_text; }

    void setFont(const QFont &font);
    QFont font() const { return m_font; }

    void setPosition(const QPointF &pos);
    QPointF position() const { return m_position; }

    // 重写setPos以确保位置变化时文本也跟着移动
    void setPos(const QPointF &pos);

    // 文本转路径功能
    DrawingPath *convertToPath() const;

    // 编辑点相关 - 文本的控制点（位置和大小）
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override { return 2; }

    // 节点信息相关 - 文本的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

protected:
    void paintShape(QPainter *painter) override;

    // 重写鼠标事件以支持文本编辑
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseDoubleClickEvent(QGraphicsSceneMouseEvent *event) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QString m_text;
    QFont m_font;
    QPointF m_position;
    qreal m_fontSize; // 字体大小，用于节点编辑
    bool m_editing;   // 是否正在编辑
};

/**
 * 直线形状 - 支持affine变换
 */
class DrawingLine : public DrawingShape
{
public:
    explicit DrawingLine(const QLineF &line = QLineF(0, 0, 100, 100), QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    void setLine(const QLineF &line);
    QLineF line() const { return m_line; }

    // 线条属性
    void setLineWidth(qreal width)
    {
        m_lineWidth = width;
        update();
    }
    qreal lineWidth() const { return m_lineWidth; }

    // 编辑点相关 - 直线的两个端点
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override { return 2; }

    // 节点信息相关 - 直线的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

protected:
    void paintShape(QPainter *painter) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QLineF m_line;
    qreal m_lineWidth = 1.0;
};

/**
 * 折线形状 - 支持多个连接的线段
 */
class DrawingPolyline : public DrawingShape
{
public:
    explicit DrawingPolyline(QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    QPainterPath shape() const override;
    QPainterPath transformedShape() const override;

    // 点操作
    void addPoint(const QPointF &point);
    void insertPoint(int index, const QPointF &point);
    void removePoint(int index);
    void setPoint(int index, const QPointF &point);
    QPointF point(int index) const;
    int pointCount() const { return m_points.size(); }
    void clearPoints()
    {
        m_points.clear();
        update();
    }

    // 线条属性
    void setLineWidth(qreal width)
    {
        m_lineWidth = width;
        update();
    }
    qreal lineWidth() const { return m_lineWidth; }

    // 闭合属性
    void setClosed(bool closed)
    {
        // qDebug() << "DrawingPolyline::setClosed called with:" << closed << "from" << m_closed;
        m_closed = closed;
        update();
    }
    bool isClosed() const { return m_closed; }

    // 编辑点相关 - 折线的所有顶点
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override { return m_points.size(); }
    void updateFromNodePoints() override;

    // 节点信息相关 - 折线的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

protected:
    void paintShape(QPainter *painter) override;

    // 重写鼠标事件以支持点编辑
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QVector<QPointF> m_points;
    qreal m_lineWidth = 1.0;
    bool m_closed = false;
    int m_activePoint = -1;
    QPointF m_dragStartPos;
};

/**
 * 多边形形状 - 闭合的多边形
 */
class DrawingPolygon : public DrawingShape
{
public:
    explicit DrawingPolygon(QGraphicsItem *parent = nullptr);

    QRectF localBounds() const override;
    QPainterPath shape() const override;
    QPainterPath transformedShape() const override;

    // 点操作
    void addPoint(const QPointF &point);
    void insertPoint(int index, const QPointF &point);
    void removePoint(int index);
    void setPoint(int index, const QPointF &point);
    QPointF point(int index) const;
    int pointCount() const { return m_points.size(); }
    void clearPoints()
    {
        m_points.clear();
        update();
    }

    // 填充属性
    void setFillRule(Qt::FillRule rule) override
    {
        m_fillRule = rule;
        update();
    }
    Qt::FillRule fillRule() const override { return m_fillRule; }

    // 编辑点相关 - 多边形的所有顶点
    QVector<QPointF> getNodePoints() const override;
    void setNodePoint(int index, const QPointF &pos) override;
    QPointF constrainNodePoint(int index, const QPointF &pos) const override;
    void beginNodeDrag(int index) override;
    void endNodeDrag(int index) override;
    int getNodePointCount() const override { return m_points.size(); }
    void updateFromNodePoints() override;

    // 节点信息相关 - 多边形的节点信息
    QVector<NodeInfo> getNodeInfo() const override;

protected:
    void paintShape(QPainter *painter) override;

    // 重写鼠标事件以支持点编辑
    void mousePressEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event) override;
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event) override;

public:
    // 序列化方法
    QByteArray serialize() const override;
    void deserialize(const QByteArray &data) override;
    DrawingShape *clone() const override;

private:
    QVector<QPointF> m_points;
    Qt::FillRule m_fillRule = Qt::OddEvenFill;
    int m_activePoint = -1;
    QPointF m_dragStartPos;
};

#endif // DRAWING_SHAPE_H