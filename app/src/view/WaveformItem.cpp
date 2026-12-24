#include "view/WaveformItem.h"

#include "view/WaveformGeometry.h"

#include <QSGFlatColorMaterial>
#include <QSGGeometryNode>

#include <algorithm>

namespace scope {
namespace {

static_assert(sizeof(PlotPoint) == sizeof(QSGGeometry::Point2D));

// Points of one colour that can be hidden without being freed.
class ShapeNode : public QSGGeometryNode
{
public:
    ShapeNode(int points, QSGGeometry::DrawingMode mode, bool changesOften = false)
        : m_geometry(QSGGeometry::defaultAttributes_Point2D(), points)
    {
        m_geometry.setDrawingMode(mode);
        m_geometry.setLineWidth(1.0f); // wider lines are optional in OpenGL ES 2.0
        if (changesOften)
            m_geometry.setVertexDataPattern(QSGGeometry::StreamPattern);
        setGeometry(&m_geometry);
        setMaterial(&m_material);
    }

    PlotPoint *points() { return static_cast<PlotPoint *>(m_geometry.vertexData()); }
    void pointsChanged() { markDirty(DirtyGeometry); }

    void setColor(const QColor &color)
    {
        if (m_material.color() == color)
            return;
        m_material.setColor(color);
        markDirty(DirtyMaterial);
    }
    void setVisible(bool visible)
    {
        if (m_visible == visible)
            return;
        m_visible = visible;
        markDirty(DirtySubtreeBlocked);
    }
    bool isSubtreeBlocked() const override { return !m_visible; }

private:
    QSGGeometry m_geometry;
    QSGFlatColorMaterial m_material;
    bool m_visible = true;
};

struct PlotNode : QSGNode {
    // Division lines without the two centre lines.
    static constexpr int kGridLines = int(kDivisions) - 2 + int(kVerticalDivisions) - 2;

    PlotNode()
    {
        for (ShapeNode *node : {&grid, &axes, &traces[1], &traces[0], &markerLine, &markerEdge,
                                &markerArrow}) {
            node->setFlag(QSGNode::OwnedByParent, false);
            appendChildNode(node); // channel 1 is drawn over channel 2
        }

        PlotPoint *gridPoint = grid.points();
        PlotPoint *axisPoint = axes.points();
        const auto addLine = [&](bool centre, PlotPoint from, PlotPoint to) {
            PlotPoint *&out = centre ? axisPoint : gridPoint;
            *out++ = from;
            *out++ = to;
        };
        for (std::uint32_t i = 1; i < kDivisions; ++i) {
            const float x = float(i) * kPixelsPerDivisionX + 0.5f;
            addLine(i == kDivisions / 2, {x, 0.0f}, {x, float(kPlotHeight)});
        }
        for (std::uint32_t i = 1; i < kVerticalDivisions; ++i) {
            const float y = float(i) * kPixelsPerDivisionY + 0.5f;
            addLine(i == kVerticalDivisions / 2, {0.0f, y}, {float(kColumns), y});
        }
    }

    ShapeNode grid{2 * kGridLines, QSGGeometry::DrawLines};
    ShapeNode axes{4, QSGGeometry::DrawLines};
    std::array<ShapeNode, kChannels> traces{
        ShapeNode{int(kMaxPoints), QSGGeometry::DrawLineStrip, true},
        ShapeNode{int(kMaxPoints), QSGGeometry::DrawLineStrip, true}};
    ShapeNode markerLine{2, QSGGeometry::DrawLines};
    ShapeNode markerEdge{3, QSGGeometry::DrawTriangles}; // sets the arrow off from a trace
    ShapeNode markerArrow{3, QSGGeometry::DrawTriangles};
    int drawnRevision = -1; // of the settings
};

} // namespace

WaveformItem::WaveformItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
    setClip(true); // large signals run off the plot
}

void WaveformItem::setPanel(FrontPanel *panel)
{
    if (panel == m_panel)
        return;
    if (m_panel) {
        disconnect(m_panel, nullptr, this, nullptr);
        disconnect(m_panel->settings(), nullptr, this, nullptr);
    }
    m_panel = panel;
    if (m_panel) {
        connect(m_panel, &FrontPanel::frameWaiting, this, &QQuickItem::update);
        connect(m_panel->settings(), &SettingsModel::changed, this, &QQuickItem::update);
    }
    update();
}

QSGNode *WaveformItem::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if (!m_panel)
        return node;
    auto *plot = static_cast<PlotNode *>(node);
    if (!plot)
        plot = new PlotNode;

    const SettingsModel &settings = *m_panel->settings();
    LatestValue<DisplayFrame> &frames = m_panel->frames();
    const bool changed = frames.update() || plot->drawnRevision != settings.revision();
    plot->drawnRevision = settings.revision();
    const DisplayFrame &frame = frames.value();

    plot->grid.setColor(m_gridColor);
    plot->axes.setColor(m_axisColor);

    const std::array<QColor, kChannels> colors{m_channel1Color, m_channel2Color};
    for (std::size_t c = 0; c < kChannels; ++c) {
        ShapeNode &trace = plot->traces[c];
        const bool visible = settings.channel(c).enabled() && frame.pointCount > 0;
        trace.setVisible(visible);
        trace.setColor(colors[c]);
        if (visible && changed) {
            fillTrace(frame, c, float(settings.channel(c).voltsPerDiv()),
                      std::uint8_t(settings.timebaseIndex()), trace.points());
            trace.pointsChanged();
        }
    }

    // At the limits of its range the marker would otherwise fall off the plot.
    const auto source = std::size_t(settings.triggerSource());
    const float y = std::clamp(
        voltsToY(float(settings.triggerLevel()), float(settings.channel(source).voltsPerDiv())), 0.5f,
        kPlotHeight - 0.5f);
    QColor lineColor = colors[source];
    lineColor.setAlphaF(0.45f);
    plot->markerLine.setColor(lineColor);
    plot->markerArrow.setColor(colors[source]);
    plot->markerEdge.setColor(Qt::black);
    if (changed) {
        const auto setArrow = [y](ShapeNode &shape, float width, float halfHeight) {
            PlotPoint *arrow = shape.points();
            arrow[0] = {float(kColumns), y - halfHeight};
            arrow[1] = {float(kColumns), y + halfHeight};
            arrow[2] = {float(kColumns) - width, y};
            shape.pointsChanged();
        };
        setArrow(plot->markerArrow, 14.0f, 8.0f);
        setArrow(plot->markerEdge, 20.0f, 12.0f);
        PlotPoint *line = plot->markerLine.points();
        line[0] = {0.0f, y};
        line[1] = {float(kColumns), y};
        plot->markerLine.pointsChanged();
    }
    return plot;
}

} // namespace scope
