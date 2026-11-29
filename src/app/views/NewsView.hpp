#pragma once

#include <string>
#include <vector>
#include <cstdint>

#include "src/app/viewmodels/NewsViewModel.hpp"

// Motor
#include "src/engine/ui/Button.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct NewsView
{
private:
    NewsViewModel newsVM;

    Button backButton;
    Button nextButton;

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
        unsigned int sectionY;
        unsigned int newsY;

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

    vector<string> wrapText(const string& text, unsigned int maxWidth) const
    {
        vector<string> lines;

        if (maxWidth == 0)
        {
            return lines;
        }

        const vector<string> characters = splitUtf8(text);

        string line;
        unsigned int currentWidth = 0;

        for (const string& character : characters)
        {
            if (currentWidth >= maxWidth)
            {
                lines.push_back(line);
                line.clear();
                currentWidth = 0;
            }

            line += character;
            currentWidth++;
        }

        if (!line.empty())
        {
            lines.push_back(line);
        }

        if (lines.empty())
        {
            lines.push_back("");
        }

        return lines;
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
        const unsigned int sectionY = 5;
        const unsigned int newsY = 9;

        const unsigned int footerY = height >= 2 ? height - 2 : 0;

        return {
            width,
            height,
            contentX,
            contentWidth,
            headerY,
            sectionY,
            newsY,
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

    void drawHeader(Canvas& canvas, const Layout& layout)
    {
        canvas.drawUTF8(
            "NEWS",
            {layout.contentX, layout.headerY},
            titleStyle
        );

        backButton.updatePosition({
            layout.contentX + layout.contentWidth - 12,
            layout.headerY
        });

        backButton.render(canvas);

        canvas.drawUTF8(
            "Noticias recientes de la plataforma",
            {layout.contentX, layout.sectionY},
            mutedStyle
        );

        nextButton.updatePosition({
            layout.contentX,
            layout.sectionY + 2
        });

        nextButton.render(canvas);
    }

    void drawNews(Canvas& canvas, const Layout& layout) const
    {
        if (!newsVM.hasNews())
        {
            const string message = "No hay mas noticias disponibles.";

            canvas.drawUTF8(
                message,
                DTool::centeredPosition(
                    message,
                    layout.newsY + 4,
                    layout.contentX,
                    layout.contentWidth
                ),
                mutedStyle
            );

            return;
        }

        const NewsEntity& news = newsVM.getNews();

        const unsigned int x = layout.contentX;
        unsigned int y = layout.newsY;

        canvas.drawUTF8(
            "NOTICIA #" + std::to_string(news.id),
            {x, y + 3},
            accentStyle
        );

        const string category = "Categoria: " + news.category;

        canvas.drawUTF8(
            truncateText(category, layout.contentWidth),
            {x, y + 4},
            mutedStyle
        );

        y += 6;

        const vector<string> titleLines = wrapText(
            news.title,
            layout.contentWidth
        );

        const unsigned int maxTitleLines = 3;

        for (unsigned int i = 0; i < titleLines.size() && i < maxTitleLines; i++)
        {
            if (y >= layout.footerY)
            {
                return;
            }

            canvas.drawUTF8(
                titleLines[i],
                {x, y},
                titleStyle
            );

            y++;
        }

        if (titleLines.size() > maxTitleLines)
        {
            if (y < layout.footerY)
            {
                canvas.drawUTF8("...", {x, y}, mutedStyle);
                y++;
            }
        }

        if (y >= layout.footerY)
        {
            return;
        }

        const string date = "Publicado: " + formatDate(news.publishDate);

        canvas.drawUTF8(
            date,
            {x, y + 1},
            mutedStyle
        );

        y += 3;

        if (y < layout.footerY)
        {
            canvas.drawUTF8(
                horizontalLine(layout.contentWidth),
                {x, y},
                frameStyle
            );

            y += 2;
        }

        const vector<string> contentLines = wrapText(
            news.content,
            layout.contentWidth
        );

        unsigned int displayedLines = 0;

        for (unsigned int i = 0; i < contentLines.size(); i++)
        {
            if (y >= layout.footerY)
            {
                break;
            }

            canvas.drawUTF8(
                contentLines[i],
                {x, y},
                textStyle
            );

            y++;
            displayedLines++;
        }

        if (displayedLines < contentLines.size() && y < layout.footerY)
        {
            canvas.drawUTF8(
                "...",
                {x, y},
                mutedStyle
            );
        }
    }

    void drawFooter(Canvas& canvas, const Layout& layout) const
    {
        canvas.drawUTF8(
            "GITHUB CONSOLE  |  News",
            {layout.contentX, layout.footerY},
            mutedStyle
        );
    }

public:
    NewsView()
        : newsVM()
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

        nextButton = Button(
            "Siguiente noticia >",
            {0, 0},
            normal,
            hover
        );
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
        drawNews(canvas, layout);
        drawFooter(canvas, layout);
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        bool goBack = false;
        bool loadNext = false;

        backButton.onClick(event, [&goBack]()
        {
            goBack = true;
        });

        nextButton.onClick(event, [&loadNext]()
        {
            loadNext = true;
        });

        if (goBack)
        {
            ns.pop();
            return;
        }

        if (loadNext)
        {
            newsVM.loadNextNews();
        }
    }
};