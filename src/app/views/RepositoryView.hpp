#pragma once

#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>

#include "src/app/viewmodels/RepositoryViewModel.hpp"
#include "src/app/utils.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/ui/Button.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"
#include "src/engine/rendering/ansi.hpp"
#include "src/sort_algs/HeapSort.hpp"
#include "src/sort_algs/MergeSort.hpp"

using std::string;
using std::vector;

struct RepositoryView
{
private:
    enum class Tab
    {
        Code,
        Commits,
        Issues,
        PullRequest,
        Discussions
    };

    RepositoryViewModel repositoryVM;

    Tab currentTab = Tab::Code;

    // Ordenamiento.
    bool issuesDescending = true;
    bool pullRequestsDescending = true;
    bool discussionsNewestFirst = true;

    enum class CommitOrder
    {
        History,
        TitleAscending,
        TitleDescending
    };

    CommitOrder commitOrder = CommitOrder::History;

    vector<Button> tabButtons;
    vector<Button> actionButtons;

    ANSI::Style tabNormalStyle;
    ANSI::Style tabHoverStyle;
    ANSI::Style tabActiveStyle;

    ANSI::Style sectionStyle;
    ANSI::Style frameStyle;
    ANSI::Style entryNormalStyle;

private:
    // ---------------------------------------------------------
    // Inicialización
    // ---------------------------------------------------------

    void initStyles()
    {
        tabNormalStyle.foreground = ANSI::Color::White;

        tabHoverStyle.foreground = ANSI::Color::BrightMagenta;
        tabHoverStyle.bold = true;

        tabActiveStyle.foreground = ANSI::Color::BrightMagenta;
        tabActiveStyle.bold = true;
        tabActiveStyle.underline = true;

        sectionStyle.foreground = ANSI::Color::BrightMagenta;
        sectionStyle.bold = true;

        frameStyle.foreground = ANSI::Color::BrightBlack;

        entryNormalStyle.foreground = ANSI::Color::White;
    }

    void initTabs()
    {
        tabButtons.clear();

        tabButtons.emplace_back(
            Button("CODE", Point(0, 1), tabActiveStyle, tabActiveStyle));

        tabButtons.emplace_back(
            Button("COMMITS", Point(0, 1), tabNormalStyle, tabHoverStyle));

        tabButtons.emplace_back(
            Button("ISSUES", Point(0, 1), tabNormalStyle, tabHoverStyle));

        tabButtons.emplace_back(
            Button("PULL REQUEST", Point(0, 1), tabNormalStyle, tabHoverStyle));

        tabButtons.emplace_back(
            Button("DISCUSSIONS", Point(0, 1), tabNormalStyle, tabHoverStyle));
    }

    void initActions()
    {
        actionButtons.clear();

        // Índice 0: volver.
        actionButtons.emplace_back(
            Button("BACK", Point(2, 1), tabNormalStyle, tabHoverStyle));

        // Índice 1: ordenar Issues.
        actionButtons.emplace_back(
            Button("SORT PRIORITY", Point(2, 6), tabNormalStyle, tabHoverStyle));

        // Índice 2: ordenar Pull Requests.
        actionButtons.emplace_back(
            Button("SORT PRIORITY", Point(2, 6), tabNormalStyle, tabHoverStyle));

        // Índice 3: ordenar Discussions.
        actionButtons.emplace_back(
            Button("SORT DATE", Point(2, 6), tabNormalStyle, tabHoverStyle));

        actionButtons.emplace_back(
            Button("SORT TITLE", Point(52, 5), tabNormalStyle, tabHoverStyle));
    }

    void init()
    {
        initStyles();
        initTabs();
        initActions();
    }

    // ---------------------------------------------------------
    // Utilidades
    // ---------------------------------------------------------

    string truncate(const string &value, unsigned int width) const
    {
        if (value.length() <= width)
            return value;

        if (width <= 3)
            return value.substr(0, width);

        return value.substr(0, width - 3) + "...";
    }

    string issuePriorityText(int priority) const
    {
        switch (priority)
        {
        case 2:
            return "HIGH";

        case 1:
            return "MEDIUM";

        case 0:
            return "LOW";
        }

        return "UNKNOWN";
    }

    string pullRequestPriorityText(int priority) const
    {
        return issuePriorityText(priority);
    }

    string dateText(const Date &date) const
    {
        string day = date.day < 10
                         ? "0" + std::to_string(date.day)
                         : std::to_string(date.day);

        string month = date.month < 10
                           ? "0" + std::to_string(date.month)
                           : std::to_string(date.month);

        return day + "/" + month + "/" + std::to_string(date.year);
    }

    string getBranchName(uint64_t branchId) const
    {
        const auto &branches = repositoryVM.getBranches();

        for (const auto &branch : branches)
        {
            if (branch.id == branchId)
                return branch.name;
        }

        return "UNKNOWN";
    }

    string getPullRequestState(const PullRequestEntity &pullRequest) const
    {
        return pullRequest.mergedCommitId.empty() ? "OPEN" : "MERGED";
    }

    // ---------------------------------------------------------
    // Actualización de estilos y posiciones
    // ---------------------------------------------------------

    void updateTabStyles()
    {
        for (size_t i = 0; i < tabButtons.size(); ++i)
        {
            const bool active = static_cast<size_t>(currentTab) == i;

            tabButtons[i].setStyles(
                active ? tabActiveStyle : tabNormalStyle,
                active ? tabActiveStyle : tabHoverStyle);
        }
    }

    void positionTabs(const Size &size)
    {
        const unsigned int spacing = 3;

        unsigned int totalWidth = 0;

        for (const Button &button : tabButtons)
            totalWidth += button.getSize().width;

        if (tabButtons.size() > 1)
            totalWidth += spacing * (tabButtons.size() - 1);

        unsigned int x = 1;

        if (size.width > totalWidth + 2)
            x = (size.width - totalWidth) / 2;

        for (Button &button : tabButtons)
        {
            button.updatePosition(Point(x, 1));
            x += button.getSize().width + spacing;
        }
    }

    // ---------------------------------------------------------
    // Renderizado general
    // ---------------------------------------------------------

    void renderFrame(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        if (size.width < 2 || size.height < 2)
            return;

        canvas.drawUTF8("╭", Point(0, 0), frameStyle);

        canvas.drawUTF8(
            _string(size.width - 2, "─"),
            Point(1, 0),
            frameStyle);

        canvas.drawUTF8("╮", Point(size.width - 1, 0), frameStyle);

        canvas.drawUTF8("╰", Point(0, size.height - 1), frameStyle);

        canvas.drawUTF8(
            _string(size.width - 2, "─"),
            Point(1, size.height - 1),
            frameStyle);

        canvas.drawUTF8("╯", Point(size.width - 1, size.height - 1), frameStyle);

        for (unsigned int y = 1; y < size.height - 1; ++y)
        {
            canvas.drawUTF8("│", Point(0, y), frameStyle);
            canvas.drawUTF8("│", Point(size.width - 1, y), frameStyle);
        }
    }

    // ---------------------------------------------------------
    // CODE
    // ---------------------------------------------------------

    void renderCode(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        const unsigned int sidebarX = size.width / 4;

        canvas.drawUTF8("BRANCHES", Point(2, 6), sectionStyle);

        const auto &branches = repositoryVM.getBranches();

        unsigned int y = 8;

        for (const auto &branch : branches)
        {
            if (y >= size.height - 2)
                break;

            canvas.drawUTF8(
                "▸ " + branch.name,
                Point(2, y),
                entryNormalStyle);

            y += 2;
        }

        for (unsigned int y = 5; y < size.height - 1; ++y)
        {
            canvas.drawUTF8("│", Point(sidebarX, y), frameStyle);
        }

        canvas.drawUTF8(
            "SELECT A BRANCH TO EXPLORE",
            Point(sidebarX + 3, 8),
            sectionStyle);
    }

    // ---------------------------------------------------------
    // COMMITS
    // ---------------------------------------------------------

    void renderCommits(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        const Log commits = commitOrder == CommitOrder::History
                                ? repositoryVM.getCommits()
                                : repositoryVM.commitsByTitle(commitOrder == CommitOrder::TitleAscending);

        canvas.drawUTF8("COMMITS", Point(2, 6), sectionStyle);

        const string orderText =
            commitOrder == CommitOrder::History
                ? "CURRENT BRANCH HISTORY"
                : (commitOrder == CommitOrder::TitleAscending ? "ALL: TITLE A-Z" : "ALL: TITLE Z-A");

        canvas.drawUTF8(orderText, Point(14, 6), entryNormalStyle);

        const unsigned int idX = 2;
        const unsigned int titleX = 14;
        const unsigned int parentX = size.width > 65 ? size.width - 18 : 45;

        canvas.drawUTF8("ID", Point(idX, 9), sectionStyle);
        canvas.drawUTF8("TITLE", Point(titleX, 9), sectionStyle);
        canvas.drawUTF8("PARENT", Point(parentX, 9), sectionStyle);

        canvas.drawUTF8(
            _string(size.width - 4, "─"),
            Point(2, 10),
            frameStyle);

        unsigned int y = 12;

        for (const auto &commit : commits)
        {
            if (y >= size.height - 2)
                break;

            canvas.drawUTF8(
                truncate(commit.id, 10),
                Point(idX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(commit.title, 25),
                Point(titleX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(
                    commit.parentCommitId.empty()
                        ? "-"
                        : commit.parentCommitId,
                    12),
                Point(parentX, y),
                entryNormalStyle);

            y += 2;
        }
    }

    // ---------------------------------------------------------
    // ISSUES
    // ---------------------------------------------------------

    void renderIssues(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        // Se obtiene una copia porque el ordenamiento se realiza en la vista.
        vector<IssueEntity> issues = repositoryVM.getIssues();

        HeapSort::sortAscending(issues, [this](const auto &a, const auto &b) { return issuesDescending ? a.priority > b.priority : a.priority < b.priority; });

        canvas.drawUTF8("ISSUES", Point(2, 8), sectionStyle);
        canvas.drawUTF8(
            issuesDescending ? "ORDER: HIGH TO LOW" : "ORDER: LOW TO HIGH",
            Point(20, 8),
            entryNormalStyle);

        const unsigned int idX = 2;
        const unsigned int titleX = 14;
        const unsigned int descriptionX = 38;
        const unsigned int priorityX = size.width > 70 ? size.width - 15 : 55;

        canvas.drawUTF8("ID", Point(idX, 11), sectionStyle);
        canvas.drawUTF8("TITLE", Point(titleX, 11), sectionStyle);
        canvas.drawUTF8("DESCRIPTION", Point(descriptionX, 11), sectionStyle);
        canvas.drawUTF8("PRIORITY", Point(priorityX, 11), sectionStyle);

        canvas.drawUTF8(
            _string(size.width - 4, "─"),
            Point(2, 12),
            frameStyle);

        unsigned int y = 14;

        for (const auto &issue : issues)
        {
            if (y >= size.height - 2)
                break;

            canvas.drawUTF8(
                std::to_string(issue.id),
                Point(idX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(issue.title, 22),
                Point(titleX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(issue.description, 30),
                Point(descriptionX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                issuePriorityText(issue.priority),
                Point(priorityX, y),
                entryNormalStyle);

            y += 2;
        }
    }

    // ---------------------------------------------------------
    // PULL REQUESTS
    // ---------------------------------------------------------

    void renderPullRequests(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        vector pullRequests =
            repositoryVM.getPullRequests();

        MergeSort::sort(
            pullRequests,
            [this](const PullRequestEntity &a, const PullRequestEntity &b)
            {
                return pullRequestsDescending
                           ? a.priority > b.priority
                           : a.priority < b.priority;
            });

        canvas.drawUTF8("PULL REQUESTS", Point(2, 8), sectionStyle);
        canvas.drawUTF8(
            pullRequestsDescending ? "ORDER: HIGH TO LOW" : "ORDER: LOW TO HIGH",
            Point(24, 8),
            entryNormalStyle);

        const unsigned int idX = 2;
        const unsigned int titleX = 11;
        const unsigned int sourceX = 34;
        const unsigned int targetX = 55;
        const unsigned int priorityX = 75;
        const unsigned int stateX = 89;

        canvas.drawUTF8("ID", Point(idX, 11), sectionStyle);
        canvas.drawUTF8("TITLE", Point(titleX, 11), sectionStyle);
        canvas.drawUTF8("SOURCE", Point(sourceX, 11), sectionStyle);
        canvas.drawUTF8("TARGET", Point(targetX, 11), sectionStyle);
        canvas.drawUTF8("PRIORITY", Point(priorityX, 11), sectionStyle);
        canvas.drawUTF8("STATE", Point(stateX, 11), sectionStyle);

        canvas.drawUTF8(
            _string(size.width - 4, "─"),
            Point(2, 12),
            frameStyle);

        unsigned int y = 14;

        for (const auto &pullRequest : pullRequests)
        {
            if (y >= size.height - 2)
                break;

            canvas.drawUTF8(
                std::to_string(pullRequest.id),
                Point(idX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(pullRequest.title, 21),
                Point(titleX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(getBranchName(pullRequest.sourceBranchId), 19),
                Point(sourceX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(getBranchName(pullRequest.targetBranchId), 18),
                Point(targetX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                pullRequestPriorityText(pullRequest.priority),
                Point(priorityX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                getPullRequestState(pullRequest),
                Point(stateX, y),
                entryNormalStyle);

            y += 2;
        }
    }

    // ---------------------------------------------------------
    // DISCUSSIONS
    // ---------------------------------------------------------

    void renderDiscussions(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        vector discussions =
            repositoryVM.getDiscussions();

        MergeSort::sort(
            discussions,
            [this](const DiscussionEntity &a, const DiscussionEntity &b)
            {
                const Date &dateA = a.publishDate;
                const Date &dateB = b.publishDate;

                if (dateA.year != dateB.year)
                    return discussionsNewestFirst
                               ? dateA.year > dateB.year
                               : dateA.year < dateB.year;

                if (dateA.month != dateB.month)
                    return discussionsNewestFirst
                               ? dateA.month > dateB.month
                               : dateA.month < dateB.month;

                return discussionsNewestFirst
                           ? dateA.day > dateB.day
                           : dateA.day < dateB.day;
            });

        canvas.drawUTF8("DISCUSSIONS", Point(2, 8), sectionStyle);
        canvas.drawUTF8(
            discussionsNewestFirst
                ? "ORDER: NEWEST FIRST"
                : "ORDER: OLDEST FIRST",
            Point(23, 8),
            entryNormalStyle);

        const unsigned int idX = 2;
        const unsigned int contentX = 14;
        const unsigned int authorX = size.width > 85 ? size.width - 36 : 50;
        const unsigned int dateX = size.width > 85 ? size.width - 18 : 75;

        canvas.drawUTF8("ID", Point(idX, 11), sectionStyle);
        canvas.drawUTF8("CONTENT", Point(contentX, 11), sectionStyle);
        canvas.drawUTF8("AUTHOR", Point(authorX, 11), sectionStyle);
        canvas.drawUTF8("DATE", Point(dateX, 11), sectionStyle);

        canvas.drawUTF8(
            _string(size.width - 4, "─"),
            Point(2, 12),
            frameStyle);

        unsigned int y = 14;

        for (const auto &discussion : discussions)
        {
            if (y >= size.height - 2)
                break;

            canvas.drawUTF8(
                std::to_string(discussion.id),
                Point(idX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(discussion.content, authorX - contentX - 2),
                Point(contentX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                truncate(repositoryVM.getAuthorName(discussion.authorId), 15),
                Point(authorX, y),
                entryNormalStyle);

            canvas.drawUTF8(
                dateText(discussion.publishDate),
                Point(dateX, y),
                entryNormalStyle);

            y += 2;
        }
    }

    // ---------------------------------------------------------
    // Renderizado de pestañas
    // ---------------------------------------------------------

    void renderCurrentTab(Canvas &canvas)
    {
        switch (currentTab)
        {
        case Tab::Code:
            renderCode(canvas);
            break;

        case Tab::Commits:
            renderCommits(canvas);
            break;

        case Tab::Issues:
            renderIssues(canvas);
            break;

        case Tab::PullRequest:
            renderPullRequests(canvas);
            break;

        case Tab::Discussions:
            renderDiscussions(canvas);
            break;
        }
    }

    void renderActions(Canvas &canvas)
    {
        if (actionButtons.empty())
            return;

        // Volver.
        actionButtons[0].updatePosition(Point(2, 1));
        actionButtons[0].render(canvas);

        if (currentTab == Tab::Commits)
        {
            actionButtons[4].updatePosition(Point(52, 5));
            actionButtons[4].render(canvas);
        }
        else if (currentTab == Tab::Issues)
        {
            actionButtons[1].updatePosition(Point(2, 6));
            actionButtons[1].render(canvas);
        }
        else if (currentTab == Tab::PullRequest)
        {
            actionButtons[2].updatePosition(Point(2, 6));
            actionButtons[2].render(canvas);
        }
        else if (currentTab == Tab::Discussions)
        {
            actionButtons[3].updatePosition(Point(2, 6));
            actionButtons[3].render(canvas);
        }
    }

    // ---------------------------------------------------------
    // Eventos
    // ---------------------------------------------------------

    void handleTabs(const Event &event)
    {
        for (size_t i = 0; i < tabButtons.size(); ++i)
        {
            tabButtons[i].onClick(
                event,
                [this, i]()
                {
                    currentTab = static_cast<Tab>(i);
                    updateTabStyles();
                });
        }
    }

    void handleActions(const Event &event, NavigationStack &ns)
    {
        actionButtons[0].onClick(
            event,
            [&ns]()
            {
                ns.pop();
            });

        if (currentTab == Tab::Commits)
        {
            actionButtons[4].onClick(
                event,
                [this]()
                {
                    commitOrder = static_cast<CommitOrder>((static_cast<int>(commitOrder) + 1) % 3);
                });
        }
        else if (currentTab == Tab::Issues)
        {
            actionButtons[1].onClick(
                event,
                [this]()
                {
                    issuesDescending = !issuesDescending;
                });
        }
        else if (currentTab == Tab::PullRequest)
        {
            actionButtons[2].onClick(
                event,
                [this]()
                {
                    pullRequestsDescending = !pullRequestsDescending;
                });
        }
        else if (currentTab == Tab::Discussions)
        {
            actionButtons[3].onClick(
                event,
                [this]()
                {
                    discussionsNewestFirst = !discussionsNewestFirst;
                });
        }
    }

public:
    RepositoryView(uint64_t repositoryId)
        : repositoryVM(repositoryId)
    {
        init();
    }

    void render(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        updateTabStyles();
        renderFrame(canvas);
        positionTabs(size);

        for (Button &button : tabButtons)
            button.render(canvas);

        canvas.drawUTF8(
            _string(size.width - 2, "─"),
            Point(1, 4),
            frameStyle);

        renderActions(canvas);
        renderCurrentTab(canvas);
    }

    void handle(const Event &event, NavigationStack &ns)
    {
        handleTabs(event);
        handleActions(event, ns);
    }
};
