#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

#include "src/app/viewmodels/DiscussionViewModel.hpp"
#include "src/engine/ui/Button.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

using std::string;
using std::vector;
using std::uint64_t;

class DiscussionView
{
private:
    DiscussionViewModel discussionVM;

    Button backButton;

    ANSI::Style frameStyle = {ANSI::Color::BrightBlack, ANSI::Background::Black};
    ANSI::Style titleStyle = {ANSI::Color::BrightGreen, ANSI::Background::Black};
    ANSI::Style textStyle = {ANSI::Color::White, ANSI::Background::Black};
    ANSI::Style mutedStyle = {ANSI::Color::BrightBlack, ANSI::Background::Black};
    ANSI::Style accentStyle = {ANSI::Color::BrightGreen, ANSI::Background::Black};
    ANSI::Style hoverStyle = {ANSI::Color::Black, ANSI::Background::Green};

    struct Layout
    {
        unsigned int width;
        unsigned int height;
        unsigned int contentX;
        unsigned int contentWidth;
        unsigned int headerY;
        unsigned int discussionY;
        unsigned int commentsY;
        unsigned int footerY;
    };

    unsigned int textWidth(const string &text) const
    {
        return static_cast<unsigned int>(splitUtf8(text).size());
    }

    string truncateText(const string &text, unsigned int maxWidth) const
    {
        const vector<string> characters = splitUtf8(text);

        if (characters.size() <= maxWidth)
            return text;

        if (maxWidth <= 3)
        {
            string result;

            for (unsigned int i = 0; i < maxWidth; ++i)
                result += characters[i];

            return result;
        }

        string result;

        for (unsigned int i = 0; i < maxWidth - 3; ++i)
            result += characters[i];

        return result + "...";
    }

    vector<string> wrapText(const string &text, unsigned int maxWidth) const
    {
        vector<string> lines;
        const vector<string> characters = splitUtf8(text);

        if (maxWidth == 0)
            return lines;

        string line;

        for (const string &character : characters)
        {
            if (textWidth(line) >= maxWidth)
            {
                lines.push_back(line);
                line.clear();
            }

            line += character;
        }

        if (!line.empty())
            lines.push_back(line);

        if (lines.empty())
            lines.push_back("");

        return lines;
    }

    string formatDate(const Date &date) const
    {
        const string day = date.day < 10 ? "0" + std::to_string(date.day) : std::to_string(date.day);
        const string month = date.month < 10 ? "0" + std::to_string(date.month) : std::to_string(date.month);

        return day + "/" + month + "/" + std::to_string(date.year);
    }

    Layout getLayout(const Canvas &canvas) const
    {
        const Size size = canvas.getSize();

        Layout layout;
        layout.width = size.width;
        layout.height = size.height;
        layout.contentX = 4;
        layout.contentWidth = DTool::availableWidth(size.width, 8);
        layout.headerY = 3;
        layout.discussionY = 7;
        layout.commentsY = 14;
        layout.footerY = size.height - 2;

        return layout;
    }

    void drawFrame(Canvas &canvas, const Layout &layout)
    {
        const unsigned int right = layout.width - 2;
        const unsigned int bottom = layout.height - 2;

        canvas.drawUTF8("╭", {1, 1}, frameStyle);
        canvas.drawUTF8("╮", {right, 1}, frameStyle);
        canvas.drawUTF8("╰", {1, bottom}, frameStyle);
        canvas.drawUTF8("╯", {right, bottom}, frameStyle);

        for (unsigned int x = 2; x < right; ++x)
        {
            canvas.drawUTF8("─", {x, 1}, frameStyle);
            canvas.drawUTF8("─", {x, bottom}, frameStyle);
        }

        for (unsigned int y = 2; y < bottom; ++y)
        {
            canvas.drawUTF8("│", {1, y}, frameStyle);
            canvas.drawUTF8("│", {right, y}, frameStyle);
        }
    }

    void drawHeader(Canvas &canvas, const Layout &layout)
    {
        canvas.drawUTF8("DISCUSSION", {layout.contentX, layout.headerY}, titleStyle);

        backButton.updatePosition({layout.width - 15, layout.headerY});
        backButton.render(canvas);

        canvas.drawUTF8(
            string(layout.contentWidth, '-'),
            {layout.contentX, layout.headerY + 2},
            frameStyle
        );
    }

    void drawDiscussion(Canvas &canvas, const Layout &layout)
    {
        if (!discussionVM.hasDiscussion())
        {
            canvas.drawUTF8(
                "No se encontro la discusion solicitada.",
                {layout.contentX, layout.discussionY},
                mutedStyle
            );

            return;
        }

        const DiscussionEntity &discussion = discussionVM.getDiscussion();

        canvas.drawUTF8(
            "DISCUSION #" + std::to_string(discussion.id),
            {layout.contentX, layout.discussionY},
            accentStyle
        );

        canvas.drawUTF8(
            "@" + truncateText(discussionVM.getAuthorUsername(), layout.contentWidth - 1),
            {layout.contentX, layout.discussionY + 1},
            mutedStyle
        );

        const vector<string> contentLines = wrapText(discussion.content, layout.contentWidth);

        unsigned int y = layout.discussionY + 2;
        const unsigned int maxContentLines = 4;

        for (unsigned int i = 0; i < contentLines.size() && i < maxContentLines; ++i)
        {
            canvas.drawUTF8(contentLines[i], {layout.contentX, y}, textStyle);
            ++y;
        }

        if (contentLines.size() > maxContentLines)
        {
            canvas.drawUTF8("...", {layout.contentX, y}, mutedStyle);
            ++y;
        }

        canvas.drawUTF8(
            "Publicado: " + formatDate(discussion.publishDate),
            {layout.contentX, y},
            mutedStyle
        );
    }

    void drawComment(Canvas &canvas, const DiscussionViewModel::CommentData &data, unsigned int y, const Layout &layout)
    {
        canvas.drawUTF8(
            "@" + truncateText(data.authorUsername, layout.contentWidth - 1),
            {layout.contentX, y},
            accentStyle
        );

        const vector<string> contentLines = wrapText(data.comment.content, layout.contentWidth);

        unsigned int contentY = y + 1;
        const unsigned int maxContentLines = 2;

        for (unsigned int i = 0; i < contentLines.size() && i < maxContentLines; ++i)
        {
            canvas.drawUTF8(contentLines[i], {layout.contentX, contentY}, textStyle);
            ++contentY;
        }

        if (contentLines.size() > maxContentLines)
        {
            canvas.drawUTF8("...", {layout.contentX, contentY}, mutedStyle);
            ++contentY;
        }

        canvas.drawUTF8(
            formatDate(data.comment.publishDate),
            {layout.contentX, contentY},
            mutedStyle
        );
    }

    void drawComments(Canvas &canvas, const Layout &layout)
    {
        const vector<DiscussionViewModel::CommentData> &comments = discussionVM.getComments();

        canvas.drawUTF8(
            "COMENTARIOS (" + std::to_string(discussionVM.getCommentCount()) + ")",
            {layout.contentX, layout.commentsY},
            titleStyle
        );

        if (!discussionVM.hasComments())
        {
            canvas.drawUTF8(
                "Esta discusion aun no tiene comentarios.",
                {layout.contentX, layout.commentsY + 2},
                mutedStyle
            );

            return;
        }

        unsigned int y = layout.commentsY + 2;

        for (const DiscussionViewModel::CommentData &comment : comments)
        {
            if (y + 3 >= layout.footerY)
                break;

            drawComment(canvas, comment, y, layout);

            y += 5;

            if (y < layout.footerY)
            {
                canvas.drawUTF8(
                    string(layout.contentWidth, '-'),
                    {layout.contentX, y},
                    frameStyle
                );

                ++y;
            }
        }
    }

    void drawFooter(Canvas &canvas, const Layout &layout)
    {
        canvas.drawUTF8("GitHub Console", {layout.contentX, layout.footerY}, mutedStyle);
    }

public:
    DiscussionView(uint64_t discussionId)
        : discussionVM(discussionId),
          backButton("Volver", {0, 0}, textStyle, hoverStyle)
    {
    }

    void render(Canvas &canvas)
    {
        const Layout layout = getLayout(canvas);

        if (layout.width < 60 || layout.height < 20)
        {
            canvas.drawUTF8(
                "Aumenta el tamano de la terminal para visualizar esta vista.",
                {2, 2},
                textStyle
            );

            return;
        }

        drawFrame(canvas, layout);
        drawHeader(canvas, layout);
        drawDiscussion(canvas, layout);

        if (discussionVM.hasDiscussion())
            drawComments(canvas, layout);

        drawFooter(canvas, layout);
    }

    void handle(const Event &event, NavigationStack &ns)
    {
        backButton.onClick(event, [&ns]() {
            ns.pop();
        });
    }
};