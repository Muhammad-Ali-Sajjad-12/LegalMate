#pragma once
#ifndef GRAPHCANVAS_H
#define GRAPHCANVAS_H

#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>
#include <vector>
#include <cmath>
#include "LegalMate.h"

struct CanvasNode {
    int docId;
    QString label;
    QString title;
    QPointF pos;
    double radius;
    int level; // 0 = center, 1 = L1, 2 = L2
};

struct CanvasEdge {
    QPointF from;
    QPointF to;
    int weight;
    int level; // 1 = solid L1, 2 = dashed L2
};

class GraphCanvas : public QWidget
{
    Q_OBJECT

private:
    std::vector<CanvasNode> nodes;
    std::vector<CanvasEdge> edges;
    int hoveredDocId;
    bool darkMode;

public:
    GraphCanvas(QWidget* parent = nullptr) : QWidget(parent), hoveredDocId(-1), darkMode(false)
    {
        setMinimumHeight(255);
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }

    void setDarkMode(bool dark)
    {
        darkMode = dark;
        update();
    }

    void setGraphData(int centerDocId, LegalMate* app)
    {
        nodes.clear();
        edges.clear();
        hoveredDocId = -1;

        if (app == nullptr || centerDocId == -1)
        {
            update();
            return;
        }

        Document* centerDoc = app->findById(centerDocId);
        if (centerDoc == nullptr)
        {
            update();
            return;
        }

        // Center node at (0.5, 0.5) normalized, we scale to widget size in paintEvent or compute relative
        // Let's store normalized coordinates in [0..1] and map in paintEvent!
        CanvasNode cNode;
        cNode.docId = centerDocId;
        cNode.label = QString("%1").arg(centerDocId, 3, 10, QChar('0'));
        cNode.title = QString::fromStdString(centerDoc->title);
        cNode.pos = QPointF(0.5, 0.5);
        cNode.radius = 22.0;
        cNode.level = 0;
        nodes.push_back(cNode);

        LinkedList<Recommendation> recs = app->recommend(centerDocId);
        std::vector<Recommendation> l1List;
        std::vector<Recommendation> l2List;

        ListNode<Recommendation>* r = recs.getHead();
        while (r != nullptr)
        {
            if (r->data.level == 1 && (int)l1List.size() < 6)
                l1List.push_back(r->data);
            else if (r->data.level == 2 && (int)l2List.size() < 4)
                l2List.push_back(r->data);
            r = r->next;
        }

        const double pi = 3.14159265358979323846;
        int n1 = (int)l1List.size();
        for (int i = 0; i < n1; i++)
        {
            double angle = (2.0 * pi * i) / (n1 > 0 ? n1 : 1) - pi / 2.0;
            double rx = 0.25 * std::cos(angle);
            double ry = 0.25 * std::sin(angle);

            Document* d = app->findById(l1List[i].docId);
            CanvasNode node;
            node.docId = l1List[i].docId;
            node.label = QString("%1").arg(node.docId, 3, 10, QChar('0'));
            node.title = d ? QString::fromStdString(d->title) : "";
            node.pos = QPointF(0.5 + rx, 0.5 + ry);
            node.radius = 16.0;
            node.level = 1;
            nodes.push_back(node);

            CanvasEdge edge;
            edge.from = cNode.pos;
            edge.to = node.pos;
            edge.weight = l1List[i].weight;
            edge.level = 1;
            edges.push_back(edge);
        }

        // Place L2 nodes near their viaDocId L1 parent
        for (int i = 0; i < (int)l2List.size(); i++)
        {
            QPointF parentPos(0.85, 0.25);
            for (int j = 0; j < (int)nodes.size(); j++)
            {
                if (nodes[j].docId == l2List[i].viaDocId)
                {
                    parentPos = nodes[j].pos;
                    break;
                }
            }

            QPointF dir = parentPos - QPointF(0.5, 0.5);
            double len = std::sqrt(dir.x() * dir.x() + dir.y() * dir.y());
            if (len < 0.001) len = 1.0;
            QPointF offset(dir.x() / len * 0.20, dir.y() / len * 0.20);
            // Fan out multiple L2s cleanly so they don't touch L1 parent
            double jitter = (i % 2 == 0 ? 0.11 : -0.11);
            QPointF l2Pos = parentPos + offset + QPointF(-dir.y() / len * jitter, dir.x() / len * jitter);
            l2Pos.setX(std::max(0.09, std::min(0.91, l2Pos.x())));
            l2Pos.setY(std::max(0.11, std::min(0.89, l2Pos.y())));

            Document* d = app->findById(l2List[i].docId);
            CanvasNode node;
            node.docId = l2List[i].docId;
            node.label = QString("%1").arg(node.docId, 3, 10, QChar('0'));
            node.title = d ? QString::fromStdString(d->title) : "";
            node.pos = l2Pos;
            node.radius = 13.0;
            node.level = 2;
            nodes.push_back(node);

            CanvasEdge edge;
            edge.from = parentPos;
            edge.to = l2Pos;
            edge.weight = l2List[i].weight;
            edge.level = 2;
            edges.push_back(edge);
        }

        update();
    }

signals:
    void nodeClicked(int docId);

protected:
    QPointF toScreen(const QPointF& norm) const
    {
        return QPointF(norm.x() * width(), norm.y() * height());
    }

    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        // Background
        QColor bg = darkMode ? QColor("#0f172a") : QColor("#f8fafc");
        QColor border = darkMode ? QColor("#334155") : QColor("#e2e8f0");
        p.setBrush(bg);
        p.setPen(QPen(border, 1));
        p.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 8, 8);

        if (nodes.empty())
            return;

        // Draw edges first
        for (int i = 0; i < (int)edges.size(); i++)
        {
            QPointF p1 = toScreen(edges[i].from);
            QPointF p2 = toScreen(edges[i].to);

            if (edges[i].level == 1)
            {
                double thickness = std::min(4.5, 1.2 + edges[i].weight * 1.0);
                QColor edgeCol = (edges[i].weight >= 2) ? QColor("#2563eb") : QColor("#94a3b8");
                p.setPen(QPen(edgeCol, thickness));
                p.drawLine(p1, p2);

                if (edges[i].weight >= 2)
                {
                    QPointF mid = (p1 + p2) / 2.0;
                    QRectF pill(mid.x() - 21, mid.y() - 9, 42, 18);
                    p.setBrush(darkMode ? QColor("#1e293b") : QColor("#eff6ff"));
                    p.setPen(QPen(QColor("#3b82f6"), 1.0));
                    p.drawRoundedRect(pill, 6, 6);

                    p.setFont(QFont("Segoe UI", 7, QFont::Bold));
                    p.setPen(darkMode ? QColor("#93c5fd") : QColor("#1d4ed8"));
                    p.drawText(pill, Qt::AlignCenter, QString("%1 tags").arg(edges[i].weight));
                }
            }
            else
            {
                QPen dashPen(darkMode ? QColor("#475569") : QColor("#cbd5e1"), 1.5, Qt::DashLine);
                p.setPen(dashPen);
                p.drawLine(p1, p2);
            }
        }

        // Draw nodes
        for (int i = 0; i < (int)nodes.size(); i++)
        {
            QPointF center = toScreen(nodes[i].pos);
            double r = nodes[i].radius;
            bool isHovered = (nodes[i].docId == hoveredDocId);

            if (nodes[i].level == 0)
            {
                p.setBrush(darkMode ? QColor("#2563eb") : QColor("#0f172a"));
                p.setPen(QPen(QColor("#3b82f6"), 2.5));
                p.drawEllipse(center, r, r);
                p.setPen(Qt::white);
                p.setFont(QFont("Segoe UI", 9, QFont::Bold));
                p.drawText(QRectF(center.x() - r, center.y() - r, r * 2, r * 2), Qt::AlignCenter, nodes[i].label);
            }
            else if (nodes[i].level == 1)
            {
                QColor fill = isHovered ? QColor("#dbeafe") : (darkMode ? QColor("#1e293b") : QColor("#ffffff"));
                p.setBrush(fill);
                p.setPen(QPen(isHovered ? QColor("#1d4ed8") : QColor("#3b82f6"), isHovered ? 2.5 : 1.8));
                p.drawEllipse(center, r, r);
                p.setPen(darkMode ? QColor("#e2e8f0") : QColor("#1e40af"));
                p.setFont(QFont("Segoe UI", 8, QFont::Bold));
                p.drawText(QRectF(center.x() - r, center.y() - r, r * 2, r * 2), Qt::AlignCenter, nodes[i].label);
            }
            else
            {
                QColor fill = isHovered ? QColor("#f1f5f9") : (darkMode ? QColor("#1e293b") : QColor("#ffffff"));
                p.setBrush(fill);
                p.setPen(QPen(isHovered ? QColor("#475569") : QColor("#94a3b8"), 1.4));
                p.drawEllipse(center, r, r);
                p.setPen(darkMode ? QColor("#94a3b8") : QColor("#64748b"));
                p.setFont(QFont("Segoe UI", 7, QFont::Bold));
                p.drawText(QRectF(center.x() - r, center.y() - r, r * 2, r * 2), Qt::AlignCenter, nodes[i].label);
            }
        }
    }

    void mouseMoveEvent(QMouseEvent* event) override
    {
        int found = -1;
        QString tip;
        for (int i = 0; i < (int)nodes.size(); i++)
        {
            QPointF c = toScreen(nodes[i].pos);
            double dx = event->position().x() - c.x();
            double dy = event->position().y() - c.y();
            if (dx * dx + dy * dy <= nodes[i].radius * nodes[i].radius)
            {
                found = nodes[i].docId;
                tip = QString("DOC-%1: %2").arg(nodes[i].label).arg(nodes[i].title);
                break;
            }
        }
        if (found != hoveredDocId)
        {
            hoveredDocId = found;
            update();
        }
        if (found != -1)
            QToolTip::showText(event->globalPosition().toPoint(), tip, this);
        else
            QToolTip::hideText();
    }

    void mousePressEvent(QMouseEvent* event) override
    {
        for (int i = 0; i < (int)nodes.size(); i++)
        {
            if (nodes[i].level == 0) continue; // already viewing center
            QPointF c = toScreen(nodes[i].pos);
            double dx = event->position().x() - c.x();
            double dy = event->position().y() - c.y();
            if (dx * dx + dy * dy <= nodes[i].radius * nodes[i].radius)
            {
                emit nodeClicked(nodes[i].docId);
                break;
            }
        }
    }
};

#endif
