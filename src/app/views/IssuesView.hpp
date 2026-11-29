#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/viewmodels/IssuesViewModel.hpp"

// Motor
#include "src/engine/ui/Button.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct IssuesView
{
private:
    IssuesViewModel issuesVM;

    Button backButton;
    Button ascendingButton;
    Button descendingButton;

    ANSI::Style frameStyle;
    ANSI::Style titleStyle;
    ANSI::Style textStyle;
    ANSI::Style mutedStyle;
    ANSI::Style accentStyle;
    ANSI::Style hoverStyle;
    ANSI::Style selectedStyle;

    struct Layout
    {
        unsigned int width;
        unsigned int height;

        unsigned int contentX;
        unsigned int contentWidth;

        unsigned int headerY;
        unsigned int repositoryY;
        unsigned int resultsY;
        unsigned int sortingY;
        unsigned int issuesY;

        unsigned int footerY;
    };

private:
    unsigned int textWidth(const string& text) const
    {
        return static_cast<unsigned int>(splitUtf8(text).size());
    }

    string horizontalLine(unsigned int width) const
    {
        string line;

        for (unsigned int i = 0; i < width; i++)
        {
            line += "─";
        }

        return line;
    }

    string truncateText(const string& text, unsigned int maxWidth) const
    {
        const vector<string> characters = splitUtf8(text);

        if (characters.size() <= maxWidth)
        {
            return text;
        }

        if (maxWidth < 4)
        {
            string result;

            for (unsigned int i = 0; i < maxWidth; i++)
            {
                result += characters[i];
            }

            return result;
        }

        string result;

        for (unsigned int i = 0; i < maxWidth - 3; i++)
        {
            result += characters[i];
        }

        return result + "...";
    }

    string formatDate(const Date& date) const
    {
        const string day = date.day < 10
            ? "0" + std::to_string(date.day)
            : std::to_string(date.day);

        const string month = date.month < 10
            ? "0" + std::to_string(date.month)
            : std::to_string(date.month);

        return day + "/" + month + "/" + std::to_string(date.year);
    }

    Layout getLayout(const Canvas& canvas) const
    {
        const Size size = canvas.getSize();

        const unsigned int width = size.width;
        const unsigned int height = size.height;

        const unsigned int contentX = 4;
        const unsigned int contentWidth = width > 8 ? width - 8 : 0;

        const unsigned int headerY = 3;
        const unsigned int repositoryY = 5;
        const unsigned int resultsY = 8;
        const unsigned int sortingY = 10;
        const unsigned int issuesY = 15;

        const unsigned int footerY = height >= 2 ? height - 2 : 0;

        return {
            width,
            height,
            contentX,
            contentWidth,
            headerY,
            repositoryY,
            resultsY,
            sortingY,
            issuesY,
            footerY
        };
    }

    void drawFrame(Canvas& canvas, const Layout& layout) const
    {
        if (layout.width < 2 || layout.height < 2)
        {
            return;
        }

        canvas.drawUTF8(
            "╭" + horizontalLine(layout.width - 2) + "╮",
            {0, 0},
            frameStyle
        );

        for (unsigned int y = 1; y < layout.height - 1; y++)
        {
            canvas.drawUTF8("│", {0, y}, frameStyle);
            canvas.drawUTF8("│", {layout.width - 1, y}, frameStyle);
        }

        canvas.drawUTF8(
            "╰" + horizontalLine(layout.width - 2) + "╯",
            {0, layout.height - 1},
            frameStyle
        );
    }

    void updateSortingStyles()
    {
        if (issuesVM.isAscending())
        {
            ascendingButton.setStyles(selectedStyle, hoverStyle);
            descendingButton.setStyles(textStyle, hoverStyle);
        }
        else
        {
            ascendingButton.setStyles(textStyle, hoverStyle);
            descendingButton.setStyles(selectedStyle, hoverStyle);
        }
    }

    void drawHeader(Canvas& canvas, const Layout& layout)
    {
        canvas.drawUTF8(
            "ISSUES",
            {layout.contentX, layout.headerY},
            titleStyle
        );

        canvas.drawUTF8(
            "Seguimiento de incidencias del repositorio",
            {layout.contentX, layout.repositoryY},
            mutedStyle
        );

        backButton.updatePosition({
            layout.contentX + layout.contentWidth - 12,
            layout.headerY
        });

        backButton.render(canvas);
    }

    void drawSorting(Canvas& canvas, const Layout& layout)
    {
        canvas.drawUTF8(
            "ORDENAR POR PRIORIDAD",
            {layout.contentX, layout.sortingY},
            accentStyle
        );

        ascendingButton.updatePosition({
            layout.contentX,
            layout.sortingY + 1
        });

        descendingButton.updatePosition({
            layout.contentX + 20,
            layout.sortingY + 1
        });

        ascendingButton.render(canvas);
        descendingButton.render(canvas);
    }

    void drawIssue(
        Canvas& canvas,
        const IssuesViewModel::IssueData& data,
        unsigned int y,
        const Layout& layout
    ) const
    {
        const IssueEntity& issue = data.issue;
        const unsigned int x = layout.contentX;

        const string title = truncateText(
            issue.title,
            layout.contentWidth - 4
        );

        const string description = issue.description.empty()
            ? "Sin descripcion"
            : truncateText(issue.description, layout.contentWidth - 5);

        canvas.drawUTF8(
            "◆",
            {x, y},
            accentStyle
        );

        canvas.drawUTF8(
            title,
            {x + 2, y},
            titleStyle
        );

        canvas.drawUTF8(
            description,
            {x + 2, y + 1},
            textStyle
        );

        canvas.drawUTF8(
            "Autor: @" + data.authorUsername,
            {x + 2, y + 2},
            mutedStyle
        );

        const string priority = "Prioridad: " + std::to_string(issue.priority);

        canvas.drawUTF8(
            priority,
            {x + 2, y + 3},
            accentStyle
        );

        const string date = "Fecha: " + formatDate(issue.publishDate);

        canvas.drawUTF8(
            date,
            {x + layout.contentWidth - textWidth(date), y + 3},
            mutedStyle
        );

        canvas.drawUTF8(
            "Issue #" + std::to_string(issue.id),
            {x + 2, y + 4},
            mutedStyle
        );

        canvas.drawUTF8(
            horizontalLine(layout.contentWidth),
            {x, y + 5},
            frameStyle
        );
    }

    void drawIssues(Canvas& canvas, const Layout& layout) const
    {
        const vector<IssuesViewModel::IssueData>& issues = issuesVM.getIssues();

        const string count = std::to_string(issuesVM.getIssueCount()) + " issues";

        canvas.drawUTF8(
            "LISTADO",
            {layout.contentX, layout.resultsY},
            accentStyle
        );

        canvas.drawUTF8(
            count,
            {
                layout.contentX + layout.contentWidth - textWidth(count),
                layout.resultsY
            },
            mutedStyle
        );

        if (!issuesVM.hasIssues())
        {
            canvas.drawUTF8(
                "Este repositorio todavia no tiene issues.",
                {layout.contentX, layout.issuesY + 2},
                mutedStyle
            );

            return;
        }

        unsigned int y = layout.issuesY;

        for (unsigned int i = 0; i < issues.size(); i++)
        {
            if (y + 5 >= layout.footerY)
            {
                break;
            }

            drawIssue(
                canvas,
                issues[i],
                y,
                layout
            );

            y += 6;
        }
    }

    void drawFooter(Canvas& canvas, const Layout& layout) const
    {
        canvas.drawUTF8(
            "GITHUB CONSOLE  |  Issues",
            {layout.contentX, layout.footerY},
            mutedStyle
        );
    }

public:
    IssuesView(uint64_t repositoryId)
        : issuesVM(repositoryId)
    {
        frameStyle.foreground = ANSI::Color::BrightBlack;

        titleStyle.foreground = ANSI::Color::BrightWhite;
        titleStyle.bold = true;

        textStyle.foreground = ANSI::Color::White;

        mutedStyle.foreground = ANSI::Color::BrightBlack;

        accentStyle.foreground = ANSI::Color::BrightGreen;
        accentStyle.bold = true;

        ANSI::Style normal;
        normal.foreground = ANSI::Color::White;
        normal.background = ANSI::Background::Black;

        ANSI::Style hover;
        hover.foreground = ANSI::Color::Black;
        hover.background = ANSI::Background::Green;
        hover.bold = true;

        hoverStyle = hover;

        selectedStyle.foreground = ANSI::Color::BrightGreen;
        selectedStyle.background = ANSI::Background::Black;
        selectedStyle.bold = true;

        backButton = Button(
            "< Volver",
            {0, 0},
            normal,
            hover
        );

        ascendingButton = Button(
            "Prioridad ↑",
            {0, 0},
            normal,
            hover
        );

        descendingButton = Button(
            "Prioridad ↓",
            {0, 0},
            normal,
            hover
        );

        updateSortingStyles();
    }

    void render(Canvas& canvas)
    {
        const Layout layout = getLayout(canvas);

        if (layout.width < 60 || layout.height < 20)
        {
            canvas.drawUTF8(
                "La ventana es demasiado pequena",
                {2, 2},
                accentStyle
            );

            return;
        }

        drawFrame(canvas, layout);
        drawHeader(canvas, layout);
        drawSorting(canvas, layout);
        drawIssues(canvas, layout);
        drawFooter(canvas, layout);
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        bool goBack = false;
        bool sortAscending = false;
        bool sortDescending = false;

        backButton.onClick(event, [&goBack]()
        {
            goBack = true;
        });

        ascendingButton.onClick(event, [&sortAscending]()
        {
            sortAscending = true;
        });

        descendingButton.onClick(event, [&sortDescending]()
        {
            sortDescending = true;
        });

        if (goBack)
        {
            ns.pop();
            return;
        }

        if (sortAscending)
        {
            issuesVM.setAscending(true);
            updateSortingStyles();
        }

        if (sortDescending)
        {
            issuesVM.setAscending(false);
            updateSortingStyles();
        }
    }
};
