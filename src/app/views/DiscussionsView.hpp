#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/viewmodels/DiscussionsViewModel.hpp"

// Motor
#include "src/engine/ui/Button.hpp"
#include "src/engine/ui/Link.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

// Views
#include "src/app/views/DiscussionView.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct DiscussionsView
{
private:
    DiscussionsViewModel discussionsVM;

    vector<Link> discussionLinks;

    bool linksLoaded = false;

    Button backButton;

    ANSI::Style frameStyle;
    ANSI::Style titleStyle;
    ANSI::Style textStyle;
    ANSI::Style mutedStyle;
    ANSI::Style accentStyle;
    ANSI::Style hoverStyle;

    struct Layout
    {
        unsigned int width;
        unsigned int height;

        unsigned int contentX;
        unsigned int contentWidth;

        unsigned int headerY;
        unsigned int repositoryY;
        unsigned int resultsY;
        unsigned int discussionsY;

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
        const unsigned int discussionsY = 10;

        const unsigned int footerY = height >= 2 ? height - 2 : 0;

        return {
            width,
            height,
            contentX,
            contentWidth,
            headerY,
            repositoryY,
            resultsY,
            discussionsY,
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

    void updateDiscussionLinks(const Layout& layout)
    {
        if (linksLoaded)
        {
            return;
        }

        const vector<DiscussionsViewModel::DiscussionData>& discussions =
            discussionsVM.getDiscussions();

        discussionLinks.clear();

        for (const DiscussionsViewModel::DiscussionData& data : discussions)
        {
            const string content = data.discussion.content.empty()
                ? "Sin contenido"
                : truncateText(data.discussion.content, layout.contentWidth - 5);

            discussionLinks.emplace_back(
                content,
                std::to_string(data.discussion.id)
            );
        }

        linksLoaded = true;
    }

    void drawHeader(Canvas& canvas, const Layout& layout)
    {
        canvas.drawUTF8(
            "DISCUSSIONS",
            {layout.contentX, layout.headerY},
            titleStyle
        );

        canvas.drawUTF8(
            "Conversaciones del repositorio",
            {layout.contentX, layout.repositoryY},
            mutedStyle
        );

        backButton.updatePosition({
            layout.contentX + layout.contentWidth - 12,
            layout.headerY
        });

        backButton.render(canvas);
    }

    void drawDiscussion(
        Canvas& canvas,
        const DiscussionsViewModel::DiscussionData& data,
        unsigned int y,
        const Layout& layout,
        Link& discussionLink
    ) const
    {
        const DiscussionEntity& discussion = data.discussion;
        const unsigned int x = layout.contentX;

        canvas.drawUTF8(
            "◆",
            {x, y},
            accentStyle
        );

        discussionLink.render(
            canvas,
            {x + 3, y}
        );

        canvas.drawUTF8(
            "Autor: @" + data.authorUsername,
            {x + 3, y + 1},
            mutedStyle
        );

        const string date = "Fecha: " + formatDate(discussion.publishDate);

        canvas.drawUTF8(
            date,
            {x + 3, y + 2},
            mutedStyle
        );

        canvas.drawUTF8(
            horizontalLine(layout.contentWidth),
            {x, y + 3},
            frameStyle
        );
    }

    void drawDiscussions(Canvas& canvas, const Layout& layout) const
    {
        const vector<DiscussionsViewModel::DiscussionData>& discussions =
            discussionsVM.getDiscussions();

        const string count =
            std::to_string(discussionsVM.getDiscussionCount()) + " discusiones";

        canvas.drawUTF8(
            "RESULTADOS",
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

        if (!discussionsVM.hasDiscussions())
        {
            canvas.drawUTF8(
                "Este repositorio todavia no tiene discusiones.",
                {layout.contentX, layout.discussionsY + 2},
                mutedStyle
            );

            return;
        }

        unsigned int y = layout.discussionsY;

        for (unsigned int i = 0; i < discussions.size() && i < discussionLinks.size(); i++)
        {
            if (y + 3 >= layout.footerY)
            {
                break;
            }

            drawDiscussion(
                canvas,
                discussions[i],
                y,
                layout,
                const_cast<Link&>(discussionLinks[i])
            );

            y += 4;
        }
    }

    void drawFooter(Canvas& canvas, const Layout& layout) const
    {
        canvas.drawUTF8(
            "GITHUB CONSOLE  |  Discussions",
            {layout.contentX, layout.footerY},
            mutedStyle
        );
    }

public:
    DiscussionsView(uint64_t repositoryId)
        : discussionsVM(repositoryId)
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

        backButton = Button(
            "< Volver",
            {0, 0},
            normal,
            hover
        );
    }

    void render(Canvas& canvas)
    {
        const Layout layout = getLayout(canvas);

        if (layout.width < 60 || layout.height < 16)
        {
            canvas.drawUTF8(
                "La ventana es demasiado pequena",
                {2, 2},
                accentStyle
            );

            return;
        }

        updateDiscussionLinks(layout);

        drawFrame(canvas, layout);
        drawHeader(canvas, layout);
        drawDiscussions(canvas, layout);
        drawFooter(canvas, layout);
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        bool goBack = false;
        bool openDiscussion = false;

        uint64_t discussionToOpen = 0;

        backButton.onClick(event, [&goBack]()
        {
            goBack = true;
        });

        for (Link& discussionLink : discussionLinks)
        {
            discussionLink.handle(event, [&openDiscussion, &discussionToOpen](const string& id)
            {
                try
                {
                    discussionToOpen = std::stoull(id);
                    openDiscussion = true;
                }
                catch (...)
                {
                    openDiscussion = false;
                }
            });
        }

        if (goBack)
        {
            ns.pop();
            return;
        }

        if (openDiscussion)
        {
            ns.push(DiscussionView(discussionToOpen));
        }
    }
};