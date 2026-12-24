#pragma once

#include "view/FrontPanel.h"

#include <QColor>
#include <QQuickItem>

namespace scope {

// The plot: graticule, both traces and the trigger marker, drawn with
// scene-graph geometry whose size never changes. Must be 800 x 400.
class WaveformItem : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(scope::FrontPanel *panel MEMBER m_panel WRITE setPanel REQUIRED)
    Q_PROPERTY(QColor channel1Color MEMBER m_channel1Color)
    Q_PROPERTY(QColor channel2Color MEMBER m_channel2Color)
    Q_PROPERTY(QColor gridColor MEMBER m_gridColor)
    Q_PROPERTY(QColor axisColor MEMBER m_axisColor)

public:
    explicit WaveformItem(QQuickItem *parent = nullptr);

    void setPanel(FrontPanel *panel);

protected:
    // Runs on the render thread while the GUI thread is blocked.
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;

private:
    FrontPanel *m_panel = nullptr;
    QColor m_channel1Color = Qt::yellow;
    QColor m_channel2Color = Qt::cyan;
    QColor m_gridColor = Qt::darkGray;
    QColor m_axisColor = Qt::gray;
};

} // namespace scope
