#pragma once
#ifndef DSAVISUALIZER_H
#define DSAVISUALIZER_H

#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QScrollArea>
#include <QComboBox>
#include <QLineEdit>
#include <QLabel>
#include <QPainter>
#include <QMouseEvent>
#include <QToolTip>
#include <vector>
#include <cmath>
#include <algorithm>

#include "LegalMate.h"
#include "GraphCanvas.h"

// ============================================================================
// 1. AVL TREE CANVAS (Keyed by Doc ID, shows height & balance factor)
// ============================================================================
class AVLTreeCanvas : public QWidget
{
    Q_OBJECT
private:
    struct DrawnNode {
        int docId;
        QString label;
        QString subLabel;
        QString title;
        QPointF pos;
        double r;
    };
    AVLNode* root;
    bool darkMode;
    std::vector<DrawnNode> drawn;
    int hoveredId;

    int nodeHeight(AVLNode* n) const { return n ? n->height : 0; }

    void collectPositions(AVLNode* node, int depth, int& colIndex)
    {
        if (!node) return;
        collectPositions(node->left, depth + 1, colIndex);

        double x = 45.0 + colIndex * 54.0;
        double y = 42.0 + depth * 72.0;
        colIndex++;

        int bf = nodeHeight(node->left) - nodeHeight(node->right);
        DrawnNode dn;
        dn.docId = node->documnet.id;
        dn.label = QString::number(node->documnet.id);
        dn.subLabel = QString("h:%1 bf:%2").arg(node->height).arg(bf);
        dn.title = QString::fromStdString(node->documnet.id_str + " - " + node->documnet.title);
        dn.pos = QPointF(x, y);
        dn.r = 22.0;
        drawn.push_back(dn);

        collectPositions(node->right, depth + 1, colIndex);
    }

    QPointF findPos(AVLNode* node) const
    {
        if (!node) return QPointF();
        for (int i = 0; i < (int)drawn.size(); i++)
            if (drawn[i].docId == node->documnet.id) return drawn[i].pos;
        return QPointF();
    }

    void drawEdges(QPainter& p, AVLNode* node)
    {
        if (!node) return;
        QPointF pPos = findPos(node);
        p.setPen(QPen(darkMode ? QColor("#475569") : QColor("#94a3b8"), 1.8));
        if (node->left)
        {
            p.drawLine(pPos, findPos(node->left));
            drawEdges(p, node->left);
        }
        if (node->right)
        {
            p.drawLine(pPos, findPos(node->right));
            drawEdges(p, node->right);
        }
    }

public:
    AVLTreeCanvas(QWidget* parent = nullptr) : QWidget(parent), root(nullptr), darkMode(false), hoveredId(-1)
    {
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }

    void setDarkMode(bool dark) { darkMode = dark; update(); }

    void setData(AVLNode* r)
    {
        root = r;
        int h = nodeHeight(root);
        drawn.clear();
        int col = 0;
        if (root) collectPositions(root, 0, col);
        int w = std::max(880, col * 54 + 60);
        int ht = std::max(380, h * 78 + 60);
        setMinimumSize(w, ht);
        update();
    }

signals:
    void nodeClicked(int docId);

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), darkMode ? QColor("#0f172a") : QColor("#f8fafc"));

        if (!root)
        {
            p.setPen(darkMode ? QColor("#94a3b8") : QColor("#64748b"));
            p.drawText(rect(), Qt::AlignCenter, "AVL Tree is empty.");
            return;
        }

        if (drawn.empty())
        {
            int col = 0;
            collectPositions(root, 0, col);
        }

        drawEdges(p, root);

        for (int i = 0; i < (int)drawn.size(); i++)
        {
            const DrawnNode& dn = drawn[i];
            bool hov = (dn.docId == hoveredId);
            p.setBrush(hov ? QColor("#2563eb") : (darkMode ? QColor("#1e293b") : QColor("#ffffff")));
            p.setPen(QPen(QColor("#2563eb"), hov ? 2.8 : 2.0));
            p.drawEllipse(dn.pos, dn.r, dn.r);

            p.setPen(hov ? Qt::white : (darkMode ? QColor("#f8fafc") : QColor("#0f172a")));
            p.setFont(QFont("Segoe UI", 9, QFont::Bold));
            p.drawText(QRectF(dn.pos.x() - dn.r, dn.pos.y() - 12, dn.r * 2, 16), Qt::AlignCenter, dn.label);

            p.setPen(hov ? QColor("#dbeafe") : (darkMode ? QColor("#93c5fd") : QColor("#2563eb")));
            p.setFont(QFont("Segoe UI", 6));
            p.drawText(QRectF(dn.pos.x() - dn.r, dn.pos.y() + 2, dn.r * 2, 14), Qt::AlignCenter, dn.subLabel);
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        int found = -1;
        QString tip;
        for (int i = 0; i < (int)drawn.size(); i++)
        {
            double dx = e->position().x() - drawn[i].pos.x();
            double dy = e->position().y() - drawn[i].pos.y();
            if (dx * dx + dy * dy <= drawn[i].r * drawn[i].r)
            {
                found = drawn[i].docId;
                tip = drawn[i].title + " (" + drawn[i].subLabel + ")";
                break;
            }
        }
        if (found != hoveredId) { hoveredId = found; update(); }
        if (found != -1) QToolTip::showText(e->globalPosition().toPoint(), tip, this);
        else QToolTip::hideText();
    }

    void mousePressEvent(QMouseEvent* e) override
    {
        for (int i = 0; i < (int)drawn.size(); i++)
        {
            double dx = e->position().x() - drawn[i].pos.x();
            double dy = e->position().y() - drawn[i].pos.y();
            if (dx * dx + dy * dy <= drawn[i].r * drawn[i].r)
            {
                emit nodeClicked(drawn[i].docId);
                break;
            }
        }
    }
};

// ============================================================================
// 2. BST CANVAS (Keyed alphabetically A-Z by Title)
// ============================================================================
class BSTCanvas : public QWidget
{
    Q_OBJECT
private:
    struct DrawnNode {
        int docId;
        QString idLabel;
        QString shortTitle;
        QString fullTitle;
        QPointF pos;
    };
    BSTNode* root;
    bool darkMode;
    std::vector<DrawnNode> drawn;
    int hoveredId;

    int calcDepth(BSTNode* n) const
    {
        if (!n) return 0;
        return 1 + std::max(calcDepth(n->left), calcDepth(n->right));
    }

    void collectPositions(BSTNode* node, int depth, int& colIndex)
    {
        if (!node) return;
        collectPositions(node->left, depth + 1, colIndex);

        double x = 68.0 + colIndex * 112.0;
        double y = 40.0 + depth * 68.0;
        colIndex++;

        QString t = QString::fromStdString(node->d.title);
        if (t.length() > 14) t = t.left(12) + "..";

        DrawnNode dn;
        dn.docId = node->d.id;
        dn.idLabel = QString::fromStdString(node->d.id_str);
        dn.shortTitle = t;
        dn.fullTitle = QString::fromStdString(node->d.id_str + ": " + node->d.title);
        dn.pos = QPointF(x, y);
        drawn.push_back(dn);

        collectPositions(node->right, depth + 1, colIndex);
    }

    QPointF findPos(BSTNode* node) const
    {
        if (!node) return QPointF();
        for (int i = 0; i < (int)drawn.size(); i++)
            if (drawn[i].docId == node->d.id) return drawn[i].pos;
        return QPointF();
    }

    void drawEdges(QPainter& p, BSTNode* node)
    {
        if (!node) return;
        QPointF pPos = findPos(node);
        p.setPen(QPen(darkMode ? QColor("#475569") : QColor("#94a3b8"), 1.6));
        if (node->left) { p.drawLine(pPos, findPos(node->left)); drawEdges(p, node->left); }
        if (node->right) { p.drawLine(pPos, findPos(node->right)); drawEdges(p, node->right); }
    }

public:
    BSTCanvas(QWidget* parent = nullptr) : QWidget(parent), root(nullptr), darkMode(false), hoveredId(-1)
    {
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }

    void setDarkMode(bool dark) { darkMode = dark; update(); }

    void setData(BSTNode* r)
    {
        root = r;
        int d = calcDepth(root);
        drawn.clear();
        int col = 0;
        if (root) collectPositions(root, 0, col);
        int w = std::max(900, col * 112 + 80);
        int ht = std::max(400, d * 74 + 60);
        setMinimumSize(w, ht);
        update();
    }

signals:
    void nodeClicked(int docId);

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), darkMode ? QColor("#0f172a") : QColor("#f8fafc"));

        if (!root)
        {
            p.setPen(darkMode ? QColor("#94a3b8") : QColor("#64748b"));
            p.drawText(rect(), Qt::AlignCenter, "BST is empty.");
            return;
        }

        drawEdges(p, root);

        for (int i = 0; i < (int)drawn.size(); i++)
        {
            const DrawnNode& dn = drawn[i];
            bool hov = (dn.docId == hoveredId);
            QRectF box(dn.pos.x() - 48, dn.pos.y() - 18, 96, 36);

            p.setBrush(hov ? QColor("#059669") : (darkMode ? QColor("#1e293b") : QColor("#ffffff")));
            p.setPen(QPen(QColor("#059669"), hov ? 2.5 : 1.7));
            p.drawRoundedRect(box, 6, 6);

            p.setPen(hov ? Qt::white : (darkMode ? QColor("#34d399") : QColor("#047857")));
            p.setFont(QFont("Segoe UI", 7, QFont::Bold));
            p.drawText(QRectF(box.x(), box.y() + 3, box.width(), 14), Qt::AlignCenter, dn.idLabel);

            p.setPen(hov ? Qt::white : (darkMode ? QColor("#e2e8f0") : QColor("#0f172a")));
            p.setFont(QFont("Segoe UI", 7));
            p.drawText(QRectF(box.x() + 3, box.y() + 17, box.width() - 6, 15), Qt::AlignCenter, dn.shortTitle);
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        int found = -1;
        QString tip;
        for (int i = 0; i < (int)drawn.size(); i++)
        {
            QRectF box(drawn[i].pos.x() - 48, drawn[i].pos.y() - 18, 96, 36);
            if (box.contains(e->position()))
            {
                found = drawn[i].docId;
                tip = drawn[i].fullTitle;
                break;
            }
        }
        if (found != hoveredId) { hoveredId = found; update(); }
        if (found != -1) QToolTip::showText(e->globalPosition().toPoint(), tip, this);
        else QToolTip::hideText();
    }

    void mousePressEvent(QMouseEvent* e) override
    {
        for (int i = 0; i < (int)drawn.size(); i++)
        {
            QRectF box(drawn[i].pos.x() - 48, drawn[i].pos.y() - 18, 96, 36);
            if (box.contains(e->position()))
            {
                emit nodeClicked(drawn[i].docId);
                break;
            }
        }
    }
};

// ============================================================================
// 3. LINKED LIST CANVAS (Draws [Data | Next] -> [Data | Next] -> NULL)
// ============================================================================
class LinkedListCanvas : public QWidget
{
    Q_OBJECT
private:
    struct LLBox {
        int docId;
        QString idStr;
        QString shortTitle;
        QString fullTitle;
        QRectF rect;
    };
    std::vector<LLBox> boxes;
    bool darkMode;
    int hoveredId;

public:
    LinkedListCanvas(QWidget* parent = nullptr) : QWidget(parent), darkMode(false), hoveredId(-1)
    {
        setMouseTracking(true);
        setCursor(Qt::PointingHandCursor);
    }

    void setDarkMode(bool dark) { darkMode = dark; update(); }

    void setData(const LinkedList<int>* list, LegalMate* app)
    {
        boxes.clear();
        if (!list || !app) { update(); return; }

        int col = 0, row = 0;
        const int perRow = 4;
        const int boxW = 165, boxH = 46, gapX = 34, gapY = 26;

        ListNode<int>* curr = list->getHead();
        while (curr != nullptr)
        {
            Document* d = app->findById(curr->data);
            LLBox b;
            b.docId = curr->data;
            b.idStr = d ? QString::fromStdString(d->id_str) : QString::number(curr->data);
            QString t = d ? QString::fromStdString(d->title) : "";
            b.fullTitle = b.idStr + " - " + t;
            if (t.length() > 18) t = t.left(16) + "..";
            b.shortTitle = t;

            double x = 24.0 + col * (boxW + gapX);
            double y = 30.0 + row * (boxH + gapY);
            b.rect = QRectF(x, y, boxW, boxH);
            boxes.push_back(b);

            col++;
            if (col >= perRow) { col = 0; row++; }
            curr = curr->next;
        }

        int totalH = std::max(360, (row + 2) * (boxH + gapY) + 40);
        setMinimumSize(860, totalH);
        update();
    }

signals:
    void nodeClicked(int docId);

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), darkMode ? QColor("#0f172a") : QColor("#f8fafc"));

        if (boxes.empty())
        {
            p.setPen(darkMode ? QColor("#94a3b8") : QColor("#64748b"));
            p.drawText(rect(), Qt::AlignCenter, "Linked List is empty (HEAD -> NULL).");
            return;
        }

        // Draw HEAD label
        p.setPen(QColor("#d97706"));
        p.setFont(QFont("Segoe UI", 8, QFont::Bold));
        p.drawText(QRectF(24, 8, 60, 18), Qt::AlignLeft, "HEAD ↓");

        for (int i = 0; i < (int)boxes.size(); i++)
        {
            const LLBox& b = boxes[i];
            bool hov = (b.docId == hoveredId);

            // Outer node box: [ Data | Next ]
            p.setBrush(hov ? QColor("#fef3c7") : (darkMode ? QColor("#1e293b") : QColor("#ffffff")));
            p.setPen(QPen(QColor("#d97706"), hov ? 2.4 : 1.6));
            p.drawRoundedRect(b.rect, 6, 6);

            // Divider line for 'next' pointer section
            double splitX = b.rect.right() - 32;
            p.drawLine(QPointF(splitX, b.rect.top()), QPointF(splitX, b.rect.bottom()));

            // Data part
            p.setPen(darkMode && !hov ? QColor("#fbbf24") : QColor("#b45309"));
            p.setFont(QFont("Segoe UI", 8, QFont::Bold));
            p.drawText(QRectF(b.rect.x() + 6, b.rect.y() + 4, splitX - b.rect.x() - 8, 16), Qt::AlignLeft, b.idStr);

            p.setPen(darkMode && !hov ? QColor("#e2e8f0") : QColor("#0f172a"));
            p.setFont(QFont("Segoe UI", 7));
            p.drawText(QRectF(b.rect.x() + 6, b.rect.y() + 22, splitX - b.rect.x() - 8, 16), Qt::AlignLeft, b.shortTitle);

            // Next pointer dot
            QPointF ptrCenter(splitX + 16, b.rect.center().y());
            p.setBrush(QColor("#d97706"));
            p.drawEllipse(ptrCenter, 3.5, 3.5);

            // Arrow to next node or NULL
            p.setPen(QPen(QColor("#d97706"), 1.6));
            if (i + 1 < (int)boxes.size())
            {
                const LLBox& nextB = boxes[i + 1];
                if (std::abs(nextB.rect.y() - b.rect.y()) < 5.0)
                {
                    // Same row arrow
                    QPointF start(b.rect.right(), b.rect.center().y());
                    QPointF end(nextB.rect.left(), nextB.rect.center().y());
                    p.drawLine(start, end);
                    p.drawLine(end, QPointF(end.x() - 6, end.y() - 4));
                    p.drawLine(end, QPointF(end.x() - 6, end.y() + 4));
                }
                else
                {
                    // Row wrap connector
                    QPointF s1(b.rect.right(), b.rect.center().y());
                    QPointF s2(b.rect.right() + 14, b.rect.center().y());
                    QPointF s3(b.rect.right() + 14, b.rect.bottom() + 13);
                    QPointF s4(nextB.rect.left() - 12, b.rect.bottom() + 13);
                    QPointF s5(nextB.rect.left() - 12, nextB.rect.center().y());
                    QPointF end(nextB.rect.left(), nextB.rect.center().y());
                    p.drawLine(s1, s2); p.drawLine(s2, s3); p.drawLine(s3, s4);
                    p.drawLine(s4, s5); p.drawLine(s5, end);
                    p.drawLine(end, QPointF(end.x() - 6, end.y() - 4));
                    p.drawLine(end, QPointF(end.x() - 6, end.y() + 4));
                }
            }
            else
            {
                QPointF start(b.rect.right(), b.rect.center().y());
                QPointF end(b.rect.right() + 24, b.rect.center().y());
                p.drawLine(start, end);
                p.setFont(QFont("Segoe UI", 8, QFont::Bold));
                p.drawText(QRectF(end.x() + 4, b.rect.y(), 45, b.rect.height()), Qt::AlignVCenter, "NULL");
            }
        }
    }

    void mouseMoveEvent(QMouseEvent* e) override
    {
        int found = -1;
        QString tip;
        for (int i = 0; i < (int)boxes.size(); i++)
        {
            if (boxes[i].rect.contains(e->position()))
            {
                found = boxes[i].docId;
                tip = boxes[i].fullTitle;
                break;
            }
        }
        if (found != hoveredId) { hoveredId = found; update(); }
        if (found != -1) QToolTip::showText(e->globalPosition().toPoint(), tip, this);
        else QToolTip::hideText();
    }

    void mousePressEvent(QMouseEvent* e) override
    {
        for (int i = 0; i < (int)boxes.size(); i++)
        {
            if (boxes[i].rect.contains(e->position()))
            {
                emit nodeClicked(boxes[i].docId);
                break;
            }
        }
    }
};

// ============================================================================
// 4. HASH TABLE CANVAS (Draws Buckets -> Chained WordEntries -> Doc IDs)
// ============================================================================
class HashTableCanvas : public QWidget
{
    Q_OBJECT
private:
    struct BucketRow {
        int index;
        std::vector<std::pair<QString, QString>> entries; // word -> "1, 2, 4"
    };
    std::vector<BucketRow> rows;
    bool darkMode;
    int highlightBucket;

public:
    HashTableCanvas(QWidget* parent = nullptr) : QWidget(parent), darkMode(false), highlightBucket(-1) {}

    void setDarkMode(bool dark) { darkMode = dark; update(); }

    void setData(const HashTable& ht, const QString& filterWord = "")
    {
        rows.clear();
        highlightBucket = -1;

        QString cleanFilter = filterWord.trimmed().toLower();
        if (!cleanFilter.isEmpty())
            highlightBucket = ht.hashFunction(cleanFilter.toStdString());

        int sz = ht.getTableSize();
        for (int i = 0; i < sz; i++)
        {
            const LinkedList<WordEntry>& bucket = ht.getBucket(i);
            if (bucket.isEmpty()) continue;

            if (!cleanFilter.isEmpty() && i != highlightBucket)
                continue;

            BucketRow br;
            br.index = i;
            ListNode<WordEntry>* curr = bucket.getHead();
            while (curr != nullptr)
            {
                QString ids;
                ListNode<int>* idN = curr->data.docIds.getHead();
                while (idN != nullptr)
                {
                    ids += QString::number(idN->data);
                    if (idN->next) ids += ",";
                    idN = idN->next;
                }
                br.entries.push_back({QString::fromStdString(curr->data.word), ids});
                curr = curr->next;
            }
            rows.push_back(br);
            if (cleanFilter.isEmpty() && (int)rows.size() >= 35)
                break; // show first 35 non-empty buckets for smooth display
        }

        int totalH = std::max(380, (int)rows.size() * 44 + 40);
        setMinimumSize(900, totalH);
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.fillRect(rect(), darkMode ? QColor("#0f172a") : QColor("#f8fafc"));

        if (rows.empty())
        {
            p.setPen(darkMode ? QColor("#94a3b8") : QColor("#64748b"));
            p.drawText(rect(), Qt::AlignCenter, "No matching hash bucket found.");
            return;
        }

        for (int r = 0; r < (int)rows.size(); r++)
        {
            double y = 16.0 + r * 42.0;
            bool isHighlighted = (rows[r].index == highlightBucket);

            // Bucket index box
            QRectF bRect(20, y, 86, 30);
            p.setBrush(isHighlighted ? QColor("#7c3aed") : (darkMode ? QColor("#1e293b") : QColor("#ede9fe")));
            p.setPen(QPen(QColor("#7c3aed"), 1.6));
            p.drawRoundedRect(bRect, 5, 5);
            p.setPen(isHighlighted ? Qt::white : (darkMode ? QColor("#c4b5fd") : QColor("#5b21b6")));
            p.setFont(QFont("Segoe UI", 8, QFont::Bold));
            p.drawText(bRect, Qt::AlignCenter, QString("Bucket [%1]").arg(rows[r].index));

            double curX = bRect.right();
            for (int e = 0; e < (int)rows[r].entries.size(); e++)
            {
                // Arrow
                p.setPen(QPen(QColor("#7c3aed"), 1.5));
                p.drawLine(QPointF(curX, y + 15), QPointF(curX + 20, y + 15));
                p.drawLine(QPointF(curX + 20, y + 15), QPointF(curX + 15, y + 11));
                p.drawLine(QPointF(curX + 20, y + 15), QPointF(curX + 15, y + 19));
                curX += 20;

                QString txt = QString("\"%1\" -> [%2]").arg(rows[r].entries[e].first).arg(rows[r].entries[e].second);
                int w = std::max(120, (int)txt.length() * 7 + 20);
                QRectF eRect(curX, y, w, 30);
                p.setBrush(darkMode ? QColor("#111827") : QColor("#ffffff"));
                p.setPen(QPen(darkMode ? QColor("#475569") : QColor("#cbd5e1"), 1.2));
                p.drawRoundedRect(eRect, 5, 5);

                p.setPen(darkMode ? QColor("#f8fafc") : QColor("#0f172a"));
                p.setFont(QFont("Consolas", 8));
                p.drawText(eRect, Qt::AlignCenter, txt);
                curX = eRect.right();
            }

            // Tail -> NULL
            p.setPen(QPen(QColor("#94a3b8"), 1.2));
            p.drawLine(QPointF(curX, y + 15), QPointF(curX + 16, y + 15));
            p.setFont(QFont("Segoe UI", 7, QFont::Bold));
            p.drawText(QRectF(curX + 20, y, 40, 30), Qt::AlignVCenter, "NULL");
        }
    }
};

// ============================================================================
// 5. MAIN DSA VISUALIZER TAB WIDGET (Combines all 5 Data Structures!)
// ============================================================================
class DSAVisualizerWidget : public QWidget
{
    Q_OBJECT
private:
    LegalMate* app;
    QTabWidget* tabs;
    AVLTreeCanvas* avlCanvas;
    BSTCanvas* bstCanvas;
    LinkedListCanvas* llCanvas;
    HashTableCanvas* htCanvas;
    GraphCanvas* graphCanvas;

    QComboBox* llSelector;
    QLineEdit* htFilterInput;
    QLabel* htInfoLabel;
    QComboBox* graphDocSelector;

public:
    DSAVisualizerWidget(LegalMate* legalMateApp, QWidget* parent = nullptr)
        : QWidget(parent), app(legalMateApp)
    {
        QVBoxLayout* mainL = new QVBoxLayout(this);
        mainL->setContentsMargins(28, 22, 28, 20);
        mainL->setSpacing(12);

        QLabel* title = new QLabel("Live Data Structures Visualizer (All 5 Structures)");
        title->setObjectName("pageTitle");
        QLabel* sub = new QLabel("Inspect how your C++ structures actually look in memory — click any node to open the document.");
        sub->setObjectName("sectionHdr");
        mainL->addWidget(title);
        mainL->addWidget(sub);

        tabs = new QTabWidget();

        // Tab 1: AVL Tree
        QWidget* tAvl = new QWidget();
        QVBoxLayout* avlL = new QVBoxLayout(tAvl);
        avlL->addWidget(new QLabel("Self-Balancing AVL Tree keyed by Document ID (shows Height 'h' and Balance Factor 'bf' in {-1, 0, +1}):"));
        QScrollArea* avlScroll = new QScrollArea();
        avlScroll->setWidgetResizable(true);
        avlCanvas = new AVLTreeCanvas();
        avlScroll->setWidget(avlCanvas);
        avlL->addWidget(avlScroll);
        tabs->addTab(tAvl, "1. AVL Tree (IDs)");

        // Tab 2: BST
        QWidget* tBst = new QWidget();
        QVBoxLayout* bstL = new QVBoxLayout(tBst);
        bstL->addWidget(new QLabel("Binary Search Tree keyed alphabetically A-Z by Title (Left < Root < Right):"));
        QScrollArea* bstScroll = new QScrollArea();
        bstScroll->setWidgetResizable(true);
        bstCanvas = new BSTCanvas();
        bstScroll->setWidget(bstCanvas);
        bstL->addWidget(bstScroll);
        tabs->addTab(tBst, "2. BST (A-Z Titles)");

        // Tab 3: Linked List
        QWidget* tLl = new QWidget();
        QVBoxLayout* llL = new QVBoxLayout(tLl);
        QHBoxLayout* llTop = new QHBoxLayout();
        llTop->addWidget(new QLabel("Select Linked List to inspect:"));
        llSelector = new QComboBox();
        llSelector->setMinimumWidth(240);
        llTop->addWidget(llSelector);
        llTop->addStretch();
        llL->addLayout(llTop);
        QScrollArea* llScroll = new QScrollArea();
        llScroll->setWidgetResizable(true);
        llCanvas = new LinkedListCanvas();
        llScroll->setWidget(llCanvas);
        llL->addWidget(llScroll);
        tabs->addTab(tLl, "3. Linked List (Chains)");

        // Tab 4: Hash Table
        QWidget* tHt = new QWidget();
        QVBoxLayout* htL = new QVBoxLayout(tHt);
        QHBoxLayout* htTop = new QHBoxLayout();
        htTop->addWidget(new QLabel("Filter by keyword (shows exact hash bucket):"));
        htFilterInput = new QLineEdit();
        htFilterInput->setPlaceholderText("Type e.g. rent, bail, tenant (or leave empty to see first 35 buckets)...");
        htTop->addWidget(htFilterInput);
        htL->addLayout(htTop);
        htInfoLabel = new QLabel("");
        htL->addWidget(htInfoLabel);
        QScrollArea* htScroll = new QScrollArea();
        htScroll->setWidgetResizable(true);
        htCanvas = new HashTableCanvas();
        htScroll->setWidget(htCanvas);
        htL->addWidget(htScroll);
        tabs->addTab(tHt, "4. Hash Table (Buckets)");

        // Tab 5: Graph
        QWidget* tGr = new QWidget();
        QVBoxLayout* grL = new QVBoxLayout(tGr);
        QHBoxLayout* grTop = new QHBoxLayout();
        grTop->addWidget(new QLabel("Center Document for Tag Network Graph (BFS Depth 2):"));
        graphDocSelector = new QComboBox();
        graphDocSelector->setMinimumWidth(340);
        grTop->addWidget(graphDocSelector);
        grTop->addStretch();
        grL->addLayout(grTop);
        graphCanvas = new GraphCanvas();
        graphCanvas->setMinimumHeight(400);
        grL->addWidget(graphCanvas, 1);
        tabs->addTab(tGr, "5. Graph (Tag Network)");

        mainL->addWidget(tabs, 1);

        // Signals
        connect(avlCanvas, &AVLTreeCanvas::nodeClicked, this, &DSAVisualizerWidget::openDocumentRequested);
        connect(bstCanvas, &BSTCanvas::nodeClicked, this, &DSAVisualizerWidget::openDocumentRequested);
        connect(llCanvas, &LinkedListCanvas::nodeClicked, this, &DSAVisualizerWidget::openDocumentRequested);
        connect(graphCanvas, &GraphCanvas::nodeClicked, this, &DSAVisualizerWidget::openDocumentRequested);

        connect(llSelector, &QComboBox::currentTextChanged, this, [this](const QString& txt) {
            if (!app || txt.isEmpty()) return;
            if (txt == "All Documents (Master List)")
                llCanvas->setData(&app->getAllIds(), app);
            else
                llCanvas->setData(app->getCategory(txt.toStdString()), app);
        });

        connect(htFilterInput, &QLineEdit::textChanged, this, [this](const QString& txt) {
            if (!app) return;
            htCanvas->setData(app->getHashTable(), txt);
            if (txt.trimmed().isEmpty())
                htInfoLabel->setText(QString("Showing first 35 non-empty buckets out of %1 total buckets (%2 unique keywords).")
                    .arg(app->getHashTable().getTableSize()).arg(app->keywordCount()));
            else
                htInfoLabel->setText(QString("Hash(\"%1\") = Bucket [%2]")
                    .arg(txt.trimmed().toLower())
                    .arg(app->getHashTable().hashFunction(txt.trimmed().toLower().toStdString())));
        });

        connect(graphDocSelector, &QComboBox::currentIndexChanged, this, [this](int idx) {
            if (!app || idx < 0) return;
            int docId = graphDocSelector->itemData(idx).toInt();
            graphCanvas->setGraphData(docId, app);
        });
    }

    void setDarkMode(bool dark)
    {
        avlCanvas->setDarkMode(dark);
        bstCanvas->setDarkMode(dark);
        llCanvas->setDarkMode(dark);
        htCanvas->setDarkMode(dark);
        graphCanvas->setDarkMode(dark);
    }

    void refresh()
    {
        if (!app) return;
        avlCanvas->setData(app->getAvlRoot());
        bstCanvas->setData(app->getBstRoot());

        // Refresh Linked List selector
        llSelector->blockSignals(true);
        llSelector->clear();
        llSelector->addItem("All Documents (Master List)");
        LinkedList<std::string> cats = app->getCategoryNames();
        ListNode<std::string>* c = cats.getHead();
        while (c != nullptr)
        {
            llSelector->addItem(QString::fromStdString(c->data));
            c = c->next;
        }
        llSelector->blockSignals(false);
        llCanvas->setData(&app->getAllIds(), app);

        // Refresh Hash Table
        htCanvas->setData(app->getHashTable(), htFilterInput->text());
        htInfoLabel->setText(QString("Showing first 35 non-empty buckets out of %1 total buckets (%2 unique keywords).")
            .arg(app->getHashTable().getTableSize()).arg(app->keywordCount()));

        // Refresh Graph selector
        graphDocSelector->blockSignals(true);
        graphDocSelector->clear();
        std::vector<Document> sorted = app->getTitlesSorted();
        for (int i = 0; i < (int)sorted.size(); i++)
        {
            graphDocSelector->addItem(
                QString("[%1] %2").arg(QString::fromStdString(sorted[i].id_str)).arg(QString::fromStdString(sorted[i].title)),
                sorted[i].id
            );
        }
        graphDocSelector->blockSignals(false);
        if (graphDocSelector->count() > 0)
            graphCanvas->setGraphData(graphDocSelector->itemData(0).toInt(), app);
    }

signals:
    void openDocumentRequested(int docId);
};

#endif
