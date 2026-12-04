#pragma once
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QStackedWidget>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTextEdit>
#include <QComboBox>
#include <QMessageBox>
#include <QDialog>
#include <QPixmap>
#include <QFrame>
#include <QScrollArea>
#include <QProgressBar>
#include <QCoreApplication>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QStyle>
#include <QMouseEvent>
#include <map>
#include <algorithm>

#include "LegalMate.h"
#include "GraphCanvas.h"
#include "DSAVisualizer.h"

// Custom clickable card widget for documents & search results
class DocCard : public QFrame
{
    Q_OBJECT
private:
    int docId;
public:
    DocCard(int id, QWidget* parent = nullptr) : QFrame(parent), docId(id)
    {
        setObjectName("docCard");
        setCursor(Qt::PointingHandCursor);
    }
signals:
    void clicked(int docId);
protected:
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton)
            emit clicked(docId);
        QFrame::mousePressEvent(event);
    }
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

private:
    LegalMate* app;
    int currentDocId;
    int previousPageIndex;
    bool isDarkMode;

    // Sidebar controls
    QLabel* sidebarStatusLabel;
    QPushButton* themeToggleBtn;
    QPushButton* navButtons[7];

    // Main page stack
    QStackedWidget* stack;
    DSAVisualizerWidget* dsaVisualizer;

    // Page 0: Dashboard
    QLineEdit* dashSearchInput;
    QLabel* statDocsVal;
    QLabel* statAvlSub;
    QLabel* statCatsVal;
    QLabel* statKeywordsVal;
    QLabel* statLinksVal;
    QHBoxLayout* dashCatButtonsLayout;
    QGridLayout* dashTagsGrid;
    QVBoxLayout* dashRecentCardsLayout;

    // Page 1: Search
    QLineEdit* searchInput;
    QLabel* searchStatusLabel;
    QVBoxLayout* searchCardsLayout;

    // Page 2: Categories
    QComboBox* categoryCombo;
    QLabel* categoryCountLabel;
    QVBoxLayout* categoryCardsLayout;

    // Page 3: A-Z Index (BST)
    QLabel* azCountLabel;
    QVBoxLayout* azCardsLayout;

    // Page 4: Find by ID (AVL)
    QLineEdit* idLookupInput;
    QLabel* idLookupStatusLabel;

    // Page 5: Document Viewer + Graph Recommendations
    QLabel* viewIdBadge;
    QLabel* viewCatBadge;
    QLabel* viewTitleLabel;
    QHBoxLayout* viewTagsLayout;
    QTextEdit* viewTextEdit;
    GraphCanvas* graphCanvas;
    QListWidget* viewRelatedList;

    // Page 6: Add Document
    QLineEdit* addIdInput;
    QLineEdit* addTitleInput;
    QComboBox* addCategoryCombo;
    QLineEdit* addTagsInput;
    QTextEdit* addTextInput;

    QString findDataFilePath()
    {
        QString exeDir = QCoreApplication::applicationDirPath();
        QStringList candidates = {
            exeDir + "/../../../Project1/documents.csv",
            exeDir + "/../../Project1/documents.csv",
            exeDir + "/../Project1/documents.csv",
            exeDir + "/documents.csv",
            "documents.csv",
            "../Project1/documents.csv"
        };

        for (int i = 0; i < candidates.size(); i++)
        {
            if (QFileInfo::exists(candidates[i]))
                return candidates[i];
        }
        return "documents.csv";
    }

    QString findAssetPath(const QString& fileName)
    {
        QString exeDir = QCoreApplication::applicationDirPath();
        QStringList candidates = {
            exeDir + "/assets/" + fileName,
            "assets/" + fileName,
            exeDir + "/../assets/" + fileName,
            exeDir + "/../../assets/" + fileName
        };
        for (int i = 0; i < candidates.size(); i++)
        {
            if (QFileInfo::exists(candidates[i]))
                return candidates[i];
        }
        return "";
    }

    void showImagePopup(const QString& title, const QString& imageFile, const QString& subtitle)
    {
        QDialog dlg(this);
        dlg.setWindowTitle(title);
        dlg.setFixedSize(380, 440);
        dlg.setStyleSheet("QDialog { background-color: #0b1120; } QLabel { color: #e2e8f0; }");

        QVBoxLayout* lay = new QVBoxLayout(&dlg);
        lay->setContentsMargins(20, 20, 20, 20);
        lay->setSpacing(12);
        lay->setAlignment(Qt::AlignCenter);

        QString imgPath = findAssetPath(imageFile);
        QLabel* imgLabel = new QLabel();
        imgLabel->setAlignment(Qt::AlignCenter);
        if (!imgPath.isEmpty())
        {
            QPixmap pix(imgPath);
            imgLabel->setPixmap(pix.scaled(310, 310, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
        lay->addWidget(imgLabel);

        QLabel* msgLabel = new QLabel(subtitle);
        msgLabel->setWordWrap(true);
        msgLabel->setAlignment(Qt::AlignCenter);
        msgLabel->setStyleSheet("font-size: 13px; font-weight: 600; color: #cbd5e1;");
        lay->addWidget(msgLabel);

        QPushButton* okBtn = new QPushButton("OK");
        okBtn->setCursor(Qt::PointingHandCursor);
        okBtn->setFixedWidth(120);
        okBtn->setStyleSheet("QPushButton { background-color: #2563eb; color: #ffffff; border: none; border-radius: 6px; padding: 8px 18px; font-weight: 700; font-size: 13px; } QPushButton:hover { background-color: #1d4ed8; }");
        connect(okBtn, &QPushButton::clicked, &dlg, &QDialog::accept);
        lay->addWidget(okBtn, 0, Qt::AlignCenter);

        dlg.exec();
    }

    QString formatDocId(int id)
    {
        if (id < 10)
            return QString("DOC-00%1").arg(id);
        else if (id < 100)
            return QString("DOC-0%1").arg(id);
        else
            return QString("DOC-%1").arg(id);
    }

    void clearLayout(QLayout* layout)
    {
        if (!layout) return;
        QLayoutItem* item;
        while ((item = layout->takeAt(0)) != nullptr)
        {
            if (item->layout())
                clearLayout(item->layout());
            if (item->widget())
                delete item->widget();
            delete item;
        }
    }

    QScrollArea* createCardScrollArea(QVBoxLayout*& innerLayout)
    {
        QScrollArea* scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");

        QWidget* container = new QWidget();
        container->setObjectName("scrollContainer");
        innerLayout = new QVBoxLayout(container);
        innerLayout->setContentsMargins(2, 2, 8, 12);
        innerLayout->setSpacing(10);
        innerLayout->addStretch();

        scroll->setWidget(container);
        return scroll;
    }

    DocCard* buildDocumentCard(const Document& doc, int fromPage, int score = -1, int maxScore = 1, const QStringList& queryTerms = {})
    {
        DocCard* card = new DocCard(doc.id);
        QHBoxLayout* row = new QHBoxLayout(card);
        row->setContentsMargins(16, 12, 16, 12);
        row->setSpacing(14);

        QVBoxLayout* left = new QVBoxLayout();
        left->setSpacing(6);

        // Top badges + title
        QHBoxLayout* topLine = new QHBoxLayout();
        topLine->setSpacing(8);
        QLabel* idLbl = new QLabel(QString::fromStdString(doc.id_str));
        idLbl->setObjectName("idBadge");
        QLabel* titleLbl = new QLabel(QString::fromStdString(doc.title));
        titleLbl->setObjectName("cardTitle");
        titleLbl->setWordWrap(true);
        QLabel* catLbl = new QLabel(QString::fromStdString(doc.category));
        catLbl->setObjectName("catBadge");

        topLine->addWidget(idLbl);
        topLine->addWidget(titleLbl, 1);
        topLine->addWidget(catLbl);
        left->addLayout(topLine);

        // Snippet
        QString snippet = QString::fromStdString(doc.text);
        if (snippet.length() > 135)
            snippet = snippet.left(135) + "...";
        QLabel* snipLbl = new QLabel(snippet);
        snipLbl->setObjectName("cardSnippet");
        snipLbl->setWordWrap(true);
        left->addWidget(snipLbl);

        // Tag chips
        QHBoxLayout* tagsRow = new QHBoxLayout();
        tagsRow->setSpacing(6);
        for (int i = 0; i < (int)doc.tags.size(); i++)
        {
            QString t = QString::fromStdString(doc.tags[i]);
            QLabel* tagChip = new QLabel(t);
            bool matched = false;
            for (const QString& qt : queryTerms)
            {
                if (qt.compare(t, Qt::CaseInsensitive) == 0)
                {
                    matched = true;
                    break;
                }
            }
            tagChip->setObjectName(matched ? "tagChipMatched" : "tagChip");
            tagsRow->addWidget(tagChip);
        }
        tagsRow->addStretch();
        left->addLayout(tagsRow);

        row->addLayout(left, 1);

        // Optional Relevance Score Bar on the right (for Search Results)
        if (score >= 0)
        {
            QVBoxLayout* right = new QVBoxLayout();
            right->setAlignment(Qt::AlignVCenter | Qt::AlignRight);
            right->setSpacing(4);

            QLabel* scoreNum = new QLabel(QString::number(score));
            scoreNum->setAlignment(Qt::AlignRight);
            scoreNum->setStyleSheet("font-size: 18px; font-weight: 800; color: #2563eb;");

            QLabel* scoreLbl = new QLabel("relevance");
            scoreLbl->setAlignment(Qt::AlignRight);
            scoreLbl->setStyleSheet("font-size: 10px; color: #64748b;");

            QProgressBar* bar = new QProgressBar();
            bar->setFixedSize(95, 7);
            bar->setTextVisible(false);
            bar->setRange(0, maxScore > 0 ? maxScore : 1);
            bar->setValue(score);
            bar->setObjectName("scoreBar");

            right->addWidget(scoreNum);
            right->addWidget(scoreLbl);
            right->addWidget(bar);
            row->addLayout(right);
        }

        connect(card, &DocCard::clicked, this, [this, fromPage](int id) {
            openDocumentViewer(id, fromPage);
        });
        return card;
    }

    QFrame* createStatCard(const QString& title, QLabel*& valLabel, QLabel*& subLabel, const QString& accentColor)
    {
        QFrame* card = new QFrame();
        card->setObjectName("statCard");
        card->setStyleSheet(QString("#statCard { border-top: 3px solid %1; }").arg(accentColor));
        QVBoxLayout* layout = new QVBoxLayout(card);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(3);

        valLabel = new QLabel("0");
        valLabel->setObjectName("statValue");

        QLabel* titleLbl = new QLabel(title);
        titleLbl->setObjectName("statTitle");

        subLabel = new QLabel("");
        subLabel->setStyleSheet(QString("font-size: 11px; font-weight: 600; color: %1;").arg(accentColor));

        layout->addWidget(valLabel);
        layout->addWidget(titleLbl);
        layout->addWidget(subLabel);
        return card;
    }

    void setActiveNav(int idx)
    {
        for (int i = 0; i < 7; i++)
        {
            if (navButtons[i])
            {
                navButtons[i]->setProperty("active", i == idx);
                navButtons[i]->style()->unpolish(navButtons[i]);
                navButtons[i]->style()->polish(navButtons[i]);
            }
        }
    }

    void refreshAllViews()
    {
        int docCount = app->documentCount();
        int kwCount = app->keywordCount();
        int edges = app->linkCount();
        int height = app->avlHeight();
        LinkedList<std::string> cats = app->getCategoryNames();

        sidebarStatusLabel->setText(
            QString("C++ Engine Connected\n%1 documents loaded").arg(docCount)
        );

        // Update Dashboard stats
        statDocsVal->setText(QString::number(docCount));
        statAvlSub->setText(QString("AVL tree · height %1").arg(height));
        statCatsVal->setText(QString::number(cats.size()));
        statKeywordsVal->setText(QString::number(kwCount));
        statLinksVal->setText(QString::number(edges));

        // Rebuild Dashboard Category buttons
        clearLayout(dashCatButtonsLayout);
        categoryCombo->clear();
        ListNode<std::string>* catNode = cats.getHead();
        while (catNode != nullptr)
        {
            QString catName = QString::fromStdString(catNode->data);
            const LinkedList<int>* catDocs = app->getCategory(catNode->data);
            int cSize = catDocs ? catDocs->size() : 0;

            QString safeCat = catName;
            safeCat.replace("&", "&&");
            QPushButton* btn = new QPushButton(QString("%1 · %2").arg(safeCat).arg(cSize));
            btn->setObjectName("pillBtn");
            btn->setCursor(Qt::PointingHandCursor);
            connect(btn, &QPushButton::clicked, this, [this, catName]() {
                categoryCombo->setCurrentText(catName);
                loadCategoryDocuments(catName);
                setActiveNav(2);
                stack->setCurrentIndex(2);
            });
            dashCatButtonsLayout->addWidget(btn);

            categoryCombo->addItem(catName);
            catNode = catNode->next;
        }
        dashCatButtonsLayout->addStretch();

        // Populate A-Z Cards (BST) & Compute Most-Used Tags
        std::vector<Document> sorted = app->getTitlesSorted();
        clearLayout(azCardsLayout);
        clearLayout(dashRecentCardsLayout);
        azCountLabel->setText(QString("%1 documents sorted alphabetically via Binary Search Tree").arg(sorted.size()));

        std::map<std::string, int> tagFreq;
        for (int i = 0; i < (int)sorted.size(); i++)
        {
            const Document& d = sorted[i];
            azCardsLayout->addWidget(buildDocumentCard(d, 3));

            for (int t = 0; t < (int)d.tags.size(); t++)
                tagFreq[d.tags[t]]++;
        }
        azCardsLayout->addStretch();

        // Show top 4 quick-access cards on Dashboard
        int recentLimit = std::min(4, (int)sorted.size());
        for (int i = 0; i < recentLimit; i++)
        {
            dashRecentCardsLayout->addWidget(buildDocumentCard(sorted[i], 0));
        }
        dashRecentCardsLayout->addStretch();

        // Build Most-Used Tags Cloud (top 8 tags in 2 columns so text is never clipped)
        clearLayout(dashTagsGrid);
        std::vector<std::pair<int, std::string>> rankedTags;
        for (auto& kv : tagFreq)
            rankedTags.push_back({kv.second, kv.first});
        std::sort(rankedTags.rbegin(), rankedTags.rend());

        int maxTags = std::min(8, (int)rankedTags.size());
        for (int i = 0; i < maxTags; i++)
        {
            QString tagStr = QString::fromStdString(rankedTags[i].second);
            QPushButton* tagBtn = new QPushButton(QString("%1 · %2").arg(tagStr).arg(rankedTags[i].first));
            tagBtn->setObjectName("tagCloudBtn");
            tagBtn->setCursor(Qt::PointingHandCursor);
            connect(tagBtn, &QPushButton::clicked, this, [this, tagStr]() {
                setActiveNav(1);
                stack->setCurrentIndex(1);
                runSearch(tagStr);
            });
            dashTagsGrid->addWidget(tagBtn, i / 2, i % 2);
        }

        if (categoryCombo->count() > 0)
            loadCategoryDocuments(categoryCombo->currentText());

        if (dsaVisualizer)
            dsaVisualizer->refresh();
    }

    void loadCategoryDocuments(const QString& catName)
    {
        clearLayout(categoryCardsLayout);
        const LinkedList<int>* docIds = app->getCategory(catName.toStdString());
        if (docIds == nullptr)
        {
            categoryCountLabel->setText("0 documents");
            return;
        }

        categoryCountLabel->setText(QString("%1 · %2 documents (from Category LinkedList)")
            .arg(catName).arg(docIds->size()));

        ListNode<int>* curr = docIds->getHead();
        while (curr != nullptr)
        {
            Document* d = app->findById(curr->data);
            if (d != nullptr)
                categoryCardsLayout->addWidget(buildDocumentCard(*d, 2));
            curr = curr->next;
        }
        categoryCardsLayout->addStretch();
    }

    void runSearch(const QString& query)
    {
        QString trimmed = query.trimmed();
        searchInput->setText(trimmed);
        clearLayout(searchCardsLayout);

        if (trimmed.isEmpty())
        {
            searchStatusLabel->setText("Type keywords above to search (e.g. tenant rent dispute)");
            searchCardsLayout->addStretch();
            return;
        }

        QElapsedTimer timer;
        timer.start();
        LinkedList<SearchResult> results = app->search(trimmed.toStdString());
        double ms = timer.nsecsElapsed() / 1000000.0;

        searchStatusLabel->setText(QString("%1 documents found in %2 ms · Ranked by Hash Table (+3 tag / +1 text)")
            .arg(results.size())
            .arg(QString::number(ms, 'f', 2)));

        if (results.isEmpty())
        {
            QFrame* emptyCard = new QFrame();
            emptyCard->setObjectName("panelCard");
            QVBoxLayout* emptyL = new QVBoxLayout(emptyCard);
            emptyL->setContentsMargins(24, 32, 24, 32);
            QLabel* emptyTitle = new QLabel(QString("No matching documents found for \"%1\"").arg(trimmed));
            emptyTitle->setAlignment(Qt::AlignCenter);
            emptyTitle->setStyleSheet("font-size: 15px; font-weight: 700;");
            QLabel* emptySub = new QLabel("Try another legal keyword like 'tenant', 'contract', 'bail', 'refund', or 'custody'.");
            emptySub->setAlignment(Qt::AlignCenter);
            emptySub->setStyleSheet("font-size: 12px; color: #64748b;");
            emptyL->addWidget(emptyTitle);
            emptyL->addWidget(emptySub);
            searchCardsLayout->addWidget(emptyCard);
            searchCardsLayout->addStretch();
            return;
        }

        QStringList queryTerms = trimmed.split(' ', Qt::SkipEmptyParts);
        int maxScore = 1;
        if (!results.isEmpty())
            maxScore = std::max(1, results.getHead()->data.score);

        ListNode<SearchResult>* curr = results.getHead();
        while (curr != nullptr)
        {
            Document* d = app->findById(curr->data.docId);
            if (d != nullptr)
                searchCardsLayout->addWidget(buildDocumentCard(*d, 1, curr->data.score, maxScore, queryTerms));
            curr = curr->next;
        }
        searchCardsLayout->addStretch();
    }

    void openDocumentViewer(int docId, int fromPage)
    {
        Document* d = app->findById(docId);
        if (d == nullptr)
        {
            QMessageBox::warning(this, "Not Found", QString("Document ID %1 was not found in AVL Tree.").arg(docId));
            return;
        }

        currentDocId = docId;
        previousPageIndex = fromPage;

        viewIdBadge->setText(QString::fromStdString(d->id_str));
        viewCatBadge->setText(QString::fromStdString(d->category));
        viewTitleLabel->setText(QString::fromStdString(d->title));

        clearLayout(viewTagsLayout);
        for (int i = 0; i < (int)d->tags.size(); i++)
        {
            QLabel* chip = new QLabel(QString::fromStdString(d->tags[i]));
            chip->setObjectName("tagChipMatched");
            viewTagsLayout->addWidget(chip);
        }
        viewTagsLayout->addStretch();

        viewTextEdit->setPlainText(QString::fromStdString(d->text));

        // Update Live Visual Graph Canvas!
        graphCanvas->setGraphData(docId, app);

        // Load Related Documents List below the Graph Canvas
        viewRelatedList->clear();
        LinkedList<Recommendation> recs = app->recommend(docId);
        ListNode<Recommendation>* r = recs.getHead();
        while (r != nullptr)
        {
            Document* rd = app->findById(r->data.docId);
            if (rd != nullptr)
            {
                QString levelBadge = (r->data.level == 1) ? "L1 Direct" : "L2 BFS";
                QString viaInfo = "";
                if (r->data.level == 2)
                {
                    Document* viaDoc = app->findById(r->data.viaDocId);
                    if (viaDoc != nullptr)
                        viaInfo = QString(" · via %1").arg(QString::fromStdString(viaDoc->id_str));
                }

                QString label = QString("[%1] %2\n%3 · %4 shared tag(s)%5")
                    .arg(QString::fromStdString(rd->id_str))
                    .arg(QString::fromStdString(rd->title))
                    .arg(levelBadge)
                    .arg(r->data.weight)
                    .arg(viaInfo);

                QListWidgetItem* item = new QListWidgetItem(label);
                item->setData(Qt::UserRole, rd->id);
                viewRelatedList->addItem(item);
            }
            r = r->next;
        }

        stack->setCurrentIndex(5);
    }

    void applyTheme()
    {
        if (graphCanvas)
            graphCanvas->setDarkMode(isDarkMode);
        if (dsaVisualizer)
            dsaVisualizer->setDarkMode(isDarkMode);

        if (themeToggleBtn)
            themeToggleBtn->setText(isDarkMode ? "Light Mode" : "Dark Mode");

        if (!isDarkMode)
        {
            this->setStyleSheet(R"(
                QMainWindow, #scrollContainer { background-color: #f8fafc; }
                #sidebar { background-color: #0f172a; }
                #brandBadge { background-color: #eab308; color: #0f172a; font-weight: 800; font-size: 13px; border-radius: 6px; padding: 4px 7px; }
                #brandTitle { color: #ffffff; font-size: 18px; font-weight: 800; }
                #navBtn { background-color: transparent; color: #94a3b8; text-align: left; padding: 10px 14px; border: none; border-radius: 6px; font-size: 13px; font-weight: 600; }
                #navBtn:hover { background-color: #1e293b; color: #ffffff; }
                #navBtn[active="true"] { background-color: #1d4ed8; color: #ffffff; }
                #themeBtn { background-color: #1e293b; color: #e2e8f0; border: 1px solid #334155; border-radius: 6px; padding: 7px 12px; font-size: 12px; font-weight: 600; }
                #themeBtn:hover { background-color: #334155; }
                #statCard, #panelCard, #docCard { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 10px; }
                #docCard:hover { border: 1.5px solid #3b82f6; background-color: #f8faff; }
                #statValue { font-size: 26px; font-weight: 800; color: #0f172a; }
                #statTitle { font-size: 12px; font-weight: 600; color: #475569; }
                #pageTitle { font-size: 21px; font-weight: 800; color: #0f172a; }
                #sectionHdr { font-size: 13px; font-weight: 700; color: #334155; }
                #cardTitle { font-size: 14px; font-weight: 700; color: #0f172a; }
                #cardSnippet { font-size: 12px; color: #475569; }
                #idBadge { background: #dbeafe; color: #1e40af; font-weight: 700; font-size: 11px; padding: 2px 7px; border-radius: 4px; }
                #catBadge { background: #f1f5f9; color: #475569; font-weight: 600; font-size: 11px; padding: 2px 8px; border-radius: 10px; }
                #tagChip { background: #f1f5f9; color: #475569; font-size: 11px; font-weight: 600; padding: 2px 8px; border-radius: 10px; }
                #tagChipMatched { background: #dbeafe; color: #1d4ed8; font-size: 11px; font-weight: 700; padding: 2px 8px; border-radius: 10px; }
                #tagCloudBtn { background: #fef3c7; color: #92400e; border: 1px solid #fde68a; border-radius: 12px; padding: 5px 10px; font-size: 11.5px; font-weight: 600; }
                #tagCloudBtn:hover { background: #fde68a; }
                #scoreBar { background: #e2e8f0; border: none; border-radius: 3px; }
                #scoreBar::chunk { background: #2563eb; border-radius: 3px; }
                QLineEdit, QTextEdit, QComboBox { background-color: #ffffff; border: 1px solid #cbd5e1; border-radius: 6px; padding: 8px 12px; font-size: 13px; color: #0f172a; }
                QLineEdit:focus, QTextEdit:focus { border: 1.5px solid #2563eb; }
                #primaryBtn { background-color: #2563eb; color: #ffffff; border: none; border-radius: 6px; padding: 9px 18px; font-size: 13px; font-weight: 700; }
                #primaryBtn:hover { background-color: #1d4ed8; }
                #dangerBtn { background-color: #dc2626; color: #ffffff; border: none; border-radius: 6px; padding: 7px 14px; font-size: 12px; font-weight: 700; }
                #dangerBtn:hover { background-color: #b91c1c; }
                #secondaryBtn { background-color: #e2e8f0; color: #1e293b; border: none; border-radius: 6px; padding: 7px 14px; font-size: 12px; font-weight: 600; }
                #secondaryBtn:hover { background-color: #cbd5e1; }
                #pillBtn { background-color: #eff6ff; color: #1e40af; border: 1px solid #bfdbfe; border-radius: 14px; padding: 6px 12px; font-size: 12px; font-weight: 600; }
                #pillBtn:hover { background-color: #dbeafe; }
                QListWidget { background-color: #ffffff; border: 1px solid #e2e8f0; border-radius: 8px; padding: 4px; font-size: 12.5px; color: #1e293b; }
                QListWidget::item { padding: 8px 10px; border-bottom: 1px solid #f1f5f9; border-radius: 6px; }
                QListWidget::item:hover { background-color: #f1f5f9; }
                QListWidget::item:selected { background-color: #dbeafe; color: #1e3a8a; }
                QLabel { color: #0f172a; }
                QTabWidget::pane { border: 1px solid #e2e8f0; border-radius: 8px; background: #ffffff; }
                QTabBar::tab { background: #e2e8f0; color: #334155; padding: 8px 14px; border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 4px; font-weight: 600; font-size: 12px; }
                QTabBar::tab:selected { background: #2563eb; color: #ffffff; }
            )");
        }
        else
        {
            this->setStyleSheet(R"(
                QMainWindow, #scrollContainer { background-color: #0b1120; }
                #sidebar { background-color: #060a14; border-right: 1px solid #1e293b; }
                #brandBadge { background-color: #eab308; color: #0f172a; font-weight: 800; font-size: 13px; border-radius: 6px; padding: 4px 7px; }
                #brandTitle { color: #f8fafc; font-size: 18px; font-weight: 800; }
                #navBtn { background-color: transparent; color: #94a3b8; text-align: left; padding: 10px 14px; border: none; border-radius: 6px; font-size: 13px; font-weight: 600; }
                #navBtn:hover { background-color: #1e293b; color: #ffffff; }
                #navBtn[active="true"] { background-color: #2563eb; color: #ffffff; }
                #themeBtn { background-color: #1e293b; color: #f8fafc; border: 1px solid #334155; border-radius: 6px; padding: 7px 12px; font-size: 12px; font-weight: 600; }
                #themeBtn:hover { background-color: #334155; }
                #statCard, #panelCard, #docCard { background-color: #111827; border: 1px solid #1f2937; border-radius: 10px; }
                #docCard:hover { border: 1.5px solid #3b82f6; background-color: #172033; }
                #statValue { font-size: 26px; font-weight: 800; color: #f8fafc; }
                #statTitle { font-size: 12px; font-weight: 600; color: #94a3b8; }
                #pageTitle { font-size: 21px; font-weight: 800; color: #f8fafc; }
                #sectionHdr { font-size: 13px; font-weight: 700; color: #cbd5e1; }
                #cardTitle { font-size: 14px; font-weight: 700; color: #f8fafc; }
                #cardSnippet { font-size: 12px; color: #94a3b8; }
                #idBadge { background: #1e3a8a; color: #93c5fd; font-weight: 700; font-size: 11px; padding: 2px 7px; border-radius: 4px; }
                #catBadge { background: #1f2937; color: #cbd5e1; font-weight: 600; font-size: 11px; padding: 2px 8px; border-radius: 10px; }
                #tagChip { background: #1f2937; color: #94a3b8; font-size: 11px; font-weight: 600; padding: 2px 8px; border-radius: 10px; }
                #tagChipMatched { background: #1d4ed8; color: #ffffff; font-size: 11px; font-weight: 700; padding: 2px 8px; border-radius: 10px; }
                #tagCloudBtn { background: #292524; color: #fcd34d; border: 1px solid #44403c; border-radius: 12px; padding: 5px 10px; font-size: 11.5px; font-weight: 600; }
                #tagCloudBtn:hover { background: #44403c; }
                #scoreBar { background: #1f2937; border: none; border-radius: 3px; }
                #scoreBar::chunk { background: #3b82f6; border-radius: 3px; }
                QLineEdit, QTextEdit, QComboBox { background-color: #111827; border: 1px solid #374151; border-radius: 6px; padding: 8px 12px; font-size: 13px; color: #f8fafc; }
                QLineEdit:focus, QTextEdit:focus { border: 1.5px solid #3b82f6; }
                #primaryBtn { background-color: #2563eb; color: #ffffff; border: none; border-radius: 6px; padding: 9px 18px; font-size: 13px; font-weight: 700; }
                #primaryBtn:hover { background-color: #1d4ed8; }
                #dangerBtn { background-color: #dc2626; color: #ffffff; border: none; border-radius: 6px; padding: 7px 14px; font-size: 12px; font-weight: 700; }
                #dangerBtn:hover { background-color: #b91c1c; }
                #secondaryBtn { background-color: #1f2937; color: #f8fafc; border: 1px solid #374151; border-radius: 6px; padding: 7px 14px; font-size: 12px; font-weight: 600; }
                #secondaryBtn:hover { background-color: #374151; }
                #pillBtn { background-color: #1e293b; color: #93c5fd; border: 1px solid #334155; border-radius: 14px; padding: 6px 12px; font-size: 12px; font-weight: 600; }
                #pillBtn:hover { background-color: #334155; }
                QListWidget { background-color: #111827; border: 1px solid #1f2937; border-radius: 8px; padding: 4px; font-size: 12.5px; color: #e2e8f0; }
                QListWidget::item { padding: 8px 10px; border-bottom: 1px solid #1f2937; border-radius: 6px; }
                QListWidget::item:hover { background-color: #1e293b; }
                QListWidget::item:selected { background-color: #1d4ed8; color: #ffffff; }
                QLabel { color: #e2e8f0; }
                QTabWidget::pane { border: 1px solid #1f2937; border-radius: 8px; background: #111827; }
                QTabBar::tab { background: #1f2937; color: #94a3b8; padding: 8px 14px; border-top-left-radius: 6px; border-top-right-radius: 6px; margin-right: 4px; font-weight: 600; font-size: 12px; }
                QTabBar::tab:selected { background: #2563eb; color: #ffffff; }
            )");
        }
    }

public:
    MainWindow(QWidget* parent = nullptr)
        : QMainWindow(parent), currentDocId(-1), previousPageIndex(0), isDarkMode(false), dsaVisualizer(nullptr), graphCanvas(nullptr), themeToggleBtn(nullptr)
    {
        setWindowTitle("LegalMate – AI-Based Legal Document Explorer");
        resize(1200, 760);

        QString dataPath = findDataFilePath();
        app = new LegalMate(dataPath.toStdString());
        app->loadData();

        QWidget* central = new QWidget(this);
        setCentralWidget(central);

        QHBoxLayout* mainLayout = new QHBoxLayout(central);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        // ============================================================
        // LEFT SIDEBAR
        // ============================================================
        QWidget* sidebar = new QWidget();
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(230);
        QVBoxLayout* sideLayout = new QVBoxLayout(sidebar);
        sideLayout->setContentsMargins(16, 20, 16, 16);
        sideLayout->setSpacing(8);

        QHBoxLayout* brandRow = new QHBoxLayout();
        QLabel* badge = new QLabel("LM");
        badge->setObjectName("brandBadge");
        badge->setFixedSize(32, 28);
        badge->setAlignment(Qt::AlignCenter);
        QLabel* brand = new QLabel("LegalMate");
        brand->setObjectName("brandTitle");
        brandRow->addWidget(badge);
        brandRow->addWidget(brand);
        brandRow->addStretch();
        sideLayout->addLayout(brandRow);
        sideLayout->addSpacing(14);

        QString navLabels[7] = {
            "Dashboard",
            "Keyword Search",
            "Browse Categories",
            "A-Z Index (BST)",
            "Find by ID (AVL)",
            "+ Add Document",
            "DSA Visualizer"
        };

        for (int i = 0; i < 7; i++)
        {
            navButtons[i] = new QPushButton(navLabels[i]);
            navButtons[i]->setObjectName("navBtn");
            navButtons[i]->setCursor(Qt::PointingHandCursor);
            int targetPage = i;
            if (i == 5) targetPage = 6;
            else if (i == 6) targetPage = 7;
            connect(navButtons[i], &QPushButton::clicked, this, [this, i, targetPage]() {
                setActiveNav(i);
                stack->setCurrentIndex(targetPage);
            });
            sideLayout->addWidget(navButtons[i]);
        }

        sideLayout->addStretch();

        themeToggleBtn = new QPushButton("Dark Mode");
        themeToggleBtn->setObjectName("themeBtn");
        themeToggleBtn->setCursor(Qt::PointingHandCursor);
        connect(themeToggleBtn, &QPushButton::clicked, this, [this]() {
            isDarkMode = !isDarkMode;
            applyTheme();
        });
        sideLayout->addWidget(themeToggleBtn);
        sideLayout->addSpacing(6);

        sidebarStatusLabel = new QLabel("C++ Engine Connected");
        sidebarStatusLabel->setStyleSheet("color: #64748b; font-size: 11px; padding: 8px; border-top: 1px solid #1e293b;");
        sideLayout->addWidget(sidebarStatusLabel);

        mainLayout->addWidget(sidebar);

        // ============================================================
        // RIGHT CONTENT STACK
        // ============================================================
        stack = new QStackedWidget();
        mainLayout->addWidget(stack);

        // ---------- PAGE 0: DASHBOARD ----------
        QWidget* pDash = new QWidget();
        QVBoxLayout* dashL = new QVBoxLayout(pDash);
        dashL->setContentsMargins(28, 22, 28, 20);
        dashL->setSpacing(14);

        QLabel* dashTitle = new QLabel("Find the right legal document");
        dashTitle->setObjectName("pageTitle");
        dashL->addWidget(dashTitle);

        QHBoxLayout* dashSearchRow = new QHBoxLayout();
        dashSearchInput = new QLineEdit();
        dashSearchInput->setPlaceholderText("Search by keyword, e.g. tenant rent dispute");
        QPushButton* dashSearchBtn = new QPushButton("Search");
        dashSearchBtn->setObjectName("primaryBtn");
        dashSearchBtn->setCursor(Qt::PointingHandCursor);
        dashSearchRow->addWidget(dashSearchInput);
        dashSearchRow->addWidget(dashSearchBtn);
        dashL->addLayout(dashSearchRow);

        auto triggerDashSearch = [this]() {
            setActiveNav(1);
            stack->setCurrentIndex(1);
            runSearch(dashSearchInput->text());
        };
        connect(dashSearchBtn, &QPushButton::clicked, this, triggerDashSearch);
        connect(dashSearchInput, &QLineEdit::returnPressed, this, triggerDashSearch);

        QHBoxLayout* statsRow = new QHBoxLayout();
        statsRow->setSpacing(12);
        statsRow->addWidget(createStatCard("Documents", statDocsVal, statAvlSub, "#2563eb"));
        QLabel* catSub = nullptr;
        statsRow->addWidget(createStatCard("Categories", statCatsVal, catSub, "#059669"));
        catSub->setText("Linked lists");
        QLabel* kwSub = nullptr;
        statsRow->addWidget(createStatCard("Indexed Keywords", statKeywordsVal, kwSub, "#7c3aed"));
        kwSub->setText("Hash table");
        QLabel* lnkSub = nullptr;
        statsRow->addWidget(createStatCard("Document Links", statLinksVal, lnkSub, "#ea580c"));
        lnkSub->setText("Graph edges");
        dashL->addLayout(statsRow);

        QLabel* catHdr = new QLabel("Browse by category (click to open):");
        catHdr->setObjectName("sectionHdr");
        dashL->addWidget(catHdr);

        dashCatButtonsLayout = new QHBoxLayout();
        dashCatButtonsLayout->setSpacing(8);
        dashL->addLayout(dashCatButtonsLayout);

        // Two columns below: Quick-access cards on left, Most-used tags on right
        QHBoxLayout* bottomSplit = new QHBoxLayout();
        bottomSplit->setSpacing(16);

        QVBoxLayout* recentCol = new QVBoxLayout();
        QLabel* recHdr = new QLabel("Quick-access documents (click any card to view & explore Graph):");
        recHdr->setObjectName("sectionHdr");
        recentCol->addWidget(recHdr);
        recentCol->addWidget(createCardScrollArea(dashRecentCardsLayout));

        QFrame* tagsCard = new QFrame();
        tagsCard->setObjectName("panelCard");
        tagsCard->setFixedWidth(315);
        QVBoxLayout* tagsBox = new QVBoxLayout(tagsCard);
        tagsBox->setContentsMargins(16, 14, 16, 14);
        tagsBox->setSpacing(10);
        QLabel* tagsHdr = new QLabel("Most-used tags (click to search):");
        tagsHdr->setObjectName("sectionHdr");
        tagsBox->addWidget(tagsHdr);
        dashTagsGrid = new QGridLayout();
        dashTagsGrid->setSpacing(8);
        tagsBox->addLayout(dashTagsGrid);
        tagsBox->addStretch();

        bottomSplit->addLayout(recentCol, 2);
        bottomSplit->addWidget(tagsCard, 1);
        dashL->addLayout(bottomSplit, 1);
        stack->addWidget(pDash);

        // ---------- PAGE 1: KEYWORD SEARCH ----------
        QWidget* pSearch = new QWidget();
        QVBoxLayout* searchL = new QVBoxLayout(pSearch);
        searchL->setContentsMargins(28, 22, 28, 20);
        searchL->setSpacing(12);

        QLabel* sTitle = new QLabel("Keyword Search (Hash Table + Tag Scoring)");
        sTitle->setObjectName("pageTitle");
        searchL->addWidget(sTitle);

        QHBoxLayout* sRow = new QHBoxLayout();
        searchInput = new QLineEdit();
        searchInput->setPlaceholderText("Enter keywords (e.g. tenant rent dispute)...");
        QPushButton* sBtn = new QPushButton("Search");
        sBtn->setObjectName("primaryBtn");
        sBtn->setCursor(Qt::PointingHandCursor);
        sRow->addWidget(searchInput);
        sRow->addWidget(sBtn);
        searchL->addLayout(sRow);

        searchStatusLabel = new QLabel("Enter keywords above and press Search.");
        searchStatusLabel->setObjectName("sectionHdr");
        searchL->addWidget(searchStatusLabel);

        searchL->addWidget(createCardScrollArea(searchCardsLayout));

        connect(sBtn, &QPushButton::clicked, this, [this]() { runSearch(searchInput->text()); });
        connect(searchInput, &QLineEdit::returnPressed, this, [this]() { runSearch(searchInput->text()); });
        stack->addWidget(pSearch);

        // ---------- PAGE 2: BROWSE CATEGORIES ----------
        QWidget* pCat = new QWidget();
        QVBoxLayout* catL = new QVBoxLayout(pCat);
        catL->setContentsMargins(28, 22, 28, 20);
        catL->setSpacing(12);

        QLabel* cTitle = new QLabel("Browse by Category (Linked Lists)");
        cTitle->setObjectName("pageTitle");
        catL->addWidget(cTitle);

        QHBoxLayout* cRow = new QHBoxLayout();
        categoryCombo = new QComboBox();
        categoryCombo->setMinimumWidth(260);
        cRow->addWidget(new QLabel("Select Category:"));
        cRow->addWidget(categoryCombo);
        cRow->addStretch();
        catL->addLayout(cRow);

        categoryCountLabel = new QLabel("");
        categoryCountLabel->setObjectName("sectionHdr");
        catL->addWidget(categoryCountLabel);

        catL->addWidget(createCardScrollArea(categoryCardsLayout));

        connect(categoryCombo, &QComboBox::currentTextChanged, this, [this](const QString& txt) {
            if (!txt.isEmpty()) loadCategoryDocuments(txt);
        });
        stack->addWidget(pCat);

        // ---------- PAGE 3: A-Z INDEX (BST) ----------
        QWidget* pAZ = new QWidget();
        QVBoxLayout* azL = new QVBoxLayout(pAZ);
        azL->setContentsMargins(28, 22, 28, 20);
        azL->setSpacing(12);

        QLabel* azTitle = new QLabel("A–Z Document Index (BST In-Order Traversal)");
        azTitle->setObjectName("pageTitle");
        azL->addWidget(azTitle);

        azCountLabel = new QLabel("");
        azCountLabel->setObjectName("sectionHdr");
        azL->addWidget(azCountLabel);

        azL->addWidget(createCardScrollArea(azCardsLayout));
        stack->addWidget(pAZ);

        // ---------- PAGE 4: FIND BY ID (AVL TREE) ----------
        QWidget* pId = new QWidget();
        QVBoxLayout* idL = new QVBoxLayout(pId);
        idL->setContentsMargins(28, 22, 28, 20);
        idL->setSpacing(14);

        QLabel* idTitle = new QLabel("Direct Lookup by ID (AVL Tree · O(log n))");
        idTitle->setObjectName("pageTitle");
        idL->addWidget(idTitle);

        QHBoxLayout* idRow = new QHBoxLayout();
        idLookupInput = new QLineEdit();
        idLookupInput->setPlaceholderText("Enter numeric ID (e.g. 2 for DOC-002, 18 for DOC-018)...");
        QPushButton* idBtn = new QPushButton("Find Document");
        idBtn->setObjectName("primaryBtn");
        idBtn->setCursor(Qt::PointingHandCursor);
        idRow->addWidget(idLookupInput);
        idRow->addWidget(idBtn);
        idL->addLayout(idRow);

        idLookupStatusLabel = new QLabel("Uses self-balancing AVL Tree search.");
        idLookupStatusLabel->setObjectName("sectionHdr");
        idL->addWidget(idLookupStatusLabel);
        idL->addStretch();

        auto doIdLookup = [this]() {
            bool ok = false;
            int id = idLookupInput->text().trimmed().toInt(&ok);
            if (!ok || id <= 0)
            {
                QMessageBox::warning(this, "Invalid ID", "Please enter a valid positive numeric ID (e.g. 2).");
                return;
            }
            openDocumentViewer(id, 4);
        };
        connect(idBtn, &QPushButton::clicked, this, doIdLookup);
        connect(idLookupInput, &QLineEdit::returnPressed, this, doIdLookup);
        stack->addWidget(pId);

        // ---------- PAGE 5: DOCUMENT VIEWER + GRAPH CANVAS ----------
        QWidget* pView = new QWidget();
        QVBoxLayout* viewMainL = new QVBoxLayout(pView);
        viewMainL->setContentsMargins(24, 18, 24, 18);
        viewMainL->setSpacing(12);

        QHBoxLayout* topBar = new QHBoxLayout();
        QPushButton* backBtn = new QPushButton("← Back");
        backBtn->setObjectName("secondaryBtn");
        backBtn->setCursor(Qt::PointingHandCursor);
        connect(backBtn, &QPushButton::clicked, this, [this]() {
            stack->setCurrentIndex(previousPageIndex);
        });

        QPushButton* deleteBtn = new QPushButton("Delete Document");
        deleteBtn->setObjectName("dangerBtn");
        deleteBtn->setCursor(Qt::PointingHandCursor);
        connect(deleteBtn, &QPushButton::clicked, this, [this]() {
            if (currentDocId == -1) return;
            auto reply = QMessageBox::question(this, "Confirm Delete",
                QString("Delete document ID %1 from all 5 data structures?").arg(currentDocId),
                QMessageBox::Yes | QMessageBox::No);
            if (reply == QMessageBox::Yes)
            {
                int deletedId = currentDocId;
                app->deleteDocument(deletedId);
                app->saveData();
                refreshAllViews();
                showImagePopup("Document Deleted", "sir_deleted.jpg",
                    QString("Removed %1 from AVL, BST, Hash Table, Categories & Graph!").arg(formatDocId(deletedId)));
                stack->setCurrentIndex(0);
                setActiveNav(0);
            }
        });

        topBar->addWidget(backBtn);
        topBar->addStretch();
        topBar->addWidget(deleteBtn);
        viewMainL->addLayout(topBar);

        QHBoxLayout* splitL = new QHBoxLayout();
        splitL->setSpacing(16);

        // Left: Document Detail Card
        QFrame* docCard = new QFrame();
        docCard->setObjectName("panelCard");
        QVBoxLayout* docCardL = new QVBoxLayout(docCard);
        docCardL->setContentsMargins(22, 18, 22, 18);
        docCardL->setSpacing(10);

        QHBoxLayout* badgesRow = new QHBoxLayout();
        viewIdBadge = new QLabel("DOC-000");
        viewIdBadge->setObjectName("idBadge");
        viewCatBadge = new QLabel("Category");
        viewCatBadge->setObjectName("catBadge");
        QLabel* avlNote = new QLabel("Found via AVL lookup · O(log n)");
        avlNote->setStyleSheet("color: #64748b; font-size: 11px;");
        badgesRow->addWidget(viewIdBadge);
        badgesRow->addWidget(viewCatBadge);
        badgesRow->addStretch();
        badgesRow->addWidget(avlNote);
        docCardL->addLayout(badgesRow);

        viewTitleLabel = new QLabel("Document Title");
        viewTitleLabel->setWordWrap(true);
        viewTitleLabel->setObjectName("pageTitle");
        docCardL->addWidget(viewTitleLabel);

        viewTagsLayout = new QHBoxLayout();
        viewTagsLayout->setSpacing(6);
        docCardL->addLayout(viewTagsLayout);

        viewTextEdit = new QTextEdit();
        viewTextEdit->setReadOnly(true);
        viewTextEdit->setStyleSheet("border: none; background: transparent; font-size: 13.5px; line-height: 1.6;");
        docCardL->addWidget(viewTextEdit);

        // Right: Visual Graph Canvas + Related Documents via BFS
        QFrame* relCard = new QFrame();
        relCard->setObjectName("panelCard");
        relCard->setFixedWidth(365);
        QVBoxLayout* relL = new QVBoxLayout(relCard);
        relL->setContentsMargins(16, 14, 16, 14);
        relL->setSpacing(8);

        QLabel* relHdr = new QLabel("Related Documents (Graph BFS)");
        relHdr->setObjectName("sectionHdr");
        QLabel* relSub = new QLabel("Click any node or item below to jump to that case");
        relSub->setStyleSheet("font-size: 11px; color: #64748b;");
        relL->addWidget(relHdr);
        relL->addWidget(relSub);

        graphCanvas = new GraphCanvas();
        connect(graphCanvas, &GraphCanvas::nodeClicked, this, [this](int targetId) {
            openDocumentViewer(targetId, previousPageIndex);
        });
        relL->addWidget(graphCanvas);

        viewRelatedList = new QListWidget();
        connect(viewRelatedList, &QListWidget::itemClicked, this, [this](QListWidgetItem* item) {
            openDocumentViewer(item->data(Qt::UserRole).toInt(), previousPageIndex);
        });
        relL->addWidget(viewRelatedList, 1);

        splitL->addWidget(docCard, 2);
        splitL->addWidget(relCard, 1);
        viewMainL->addLayout(splitL);
        stack->addWidget(pView);

        // ---------- PAGE 6: ADD DOCUMENT ----------
        QWidget* pAdd = new QWidget();
        QVBoxLayout* addL = new QVBoxLayout(pAdd);
        addL->setContentsMargins(28, 22, 28, 20);
        addL->setSpacing(10);

        QLabel* addTitle = new QLabel("Add New Legal Document");
        addTitle->setObjectName("pageTitle");
        addL->addWidget(addTitle);

        addIdInput = new QLineEdit();
        addIdInput->setPlaceholderText("Numeric ID (e.g. 31 for DOC-031)");
        addTitleInput = new QLineEdit();
        addTitleInput->setPlaceholderText("Document Title");
        addCategoryCombo = new QComboBox();
        addCategoryCombo->setEditable(true);
        addCategoryCombo->addItems({"Property & Tenancy", "Contracts", "Consumer Rights", "Employment", "Family", "Criminal"});
        addTagsInput = new QLineEdit();
        addTagsInput->setPlaceholderText("Tags separated by semicolon ';' (e.g. tenant;rent;notice)");
        addTextInput = new QTextEdit();
        addTextInput->setPlaceholderText("Enter full legal document summary text...");

        QPushButton* saveDocBtn = new QPushButton("Add & Save to documents.csv");
        saveDocBtn->setObjectName("primaryBtn");
        saveDocBtn->setCursor(Qt::PointingHandCursor);

        addL->addWidget(new QLabel("Document Numeric ID:"));
        addL->addWidget(addIdInput);
        addL->addWidget(new QLabel("Title:"));
        addL->addWidget(addTitleInput);
        addL->addWidget(new QLabel("Category:"));
        addL->addWidget(addCategoryCombo);
        addL->addWidget(new QLabel("Tags (semicolon separated):"));
        addL->addWidget(addTagsInput);
        addL->addWidget(new QLabel("Full Text:"));
        addL->addWidget(addTextInput);
        addL->addWidget(saveDocBtn);

        connect(saveDocBtn, &QPushButton::clicked, this, [this]() {
            bool ok = false;
            int id = addIdInput->text().trimmed().toInt(&ok);
            QString title = addTitleInput->text().trimmed();
            QString cat = addCategoryCombo->currentText().trimmed();
            QString tagsRaw = addTagsInput->text().trimmed();
            QString text = addTextInput->toPlainText().trimmed();

            if (!ok || id <= 0 || title.isEmpty() || cat.isEmpty() || text.isEmpty())
            {
                QMessageBox::warning(this, "Missing Fields", "Please enter a valid numeric ID, Title, Category, and Text.");
                return;
            }
            if (app->findById(id) != nullptr)
            {
                QMessageBox::warning(this, "Duplicate ID", QString("Document ID %1 already exists!").arg(id));
                return;
            }

            // Keep CSV safe: prevent '|' and newlines inside fields
            title.replace('|', '-');
            cat.replace('|', '-');
            tagsRaw.replace('|', ';');
            text.replace('|', '-').replace('\n', ' ').replace('\r', ' ');

            FileManager fm;
            std::vector<std::string> tags = fm.split_tags(tagsRaw.toStdString());
            Document newDoc(id, formatDocId(id).toStdString(), title.toStdString(), cat.toStdString(), tags, text.toStdString());

            if (app->addDocument(newDoc))
            {
                app->saveData();
                refreshAllViews();
                addIdInput->clear();
                addTitleInput->clear();
                addTagsInput->clear();
                addTextInput->clear();
                showImagePopup("Document Added", "sir_added.jpg",
                    QString("Added %1 and updated all 5 data structures!").arg(formatDocId(id)));
                openDocumentViewer(id, 0);
            }
        });
        stack->addWidget(pAdd);

        // ---------- PAGE 7: DSA VISUALIZER (ALL 5 STRUCTURES) ----------
        dsaVisualizer = new DSAVisualizerWidget(app);
        connect(dsaVisualizer, &DSAVisualizerWidget::openDocumentRequested, this, [this](int docId) {
            openDocumentViewer(docId, 7);
        });
        stack->addWidget(dsaVisualizer);

        applyTheme();
        refreshAllViews();
        setActiveNav(0);
        stack->setCurrentIndex(0);
    }

    ~MainWindow()
    {
        delete app;
    }
};

#endif
