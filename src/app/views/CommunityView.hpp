#pragma once

#include <string>
#include <vector>

#include "src/app/viewmodels/CommunityViewModel.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/ansi.hpp"
#include "src/engine/ui/Button.hpp"
#include "src/engine/ui/InputField.hpp"
#include "src/engine/utils.hpp"

class CommunityView
{
private:
    CommunityViewModel communityVM;
    Button backButton;
    InputField userField;

    ANSI::Style titleStyle;
    ANSI::Style textStyle;
    ANSI::Style mutedStyle;

    static std::string fit(const std::string &text, unsigned int width)
    {
        const auto characters = splitUtf8(text);
        std::string result;

        for (unsigned int i = 0; i < characters.size() && i < width; ++i)
        {
            result += characters[i];
        }

        return result;
    }

    void draw(Canvas &canvas, const std::string &text, unsigned int x, unsigned int y, const ANSI::Style &style) const
    {
        const Size size = canvas.getSize();

        if (y + 1 < size.height && x + 1 < size.width)
        {
            canvas.drawUTF8(fit(text, size.width - x - 1), Point(x, y), style);
        }
    }

    void drawColumn(Canvas &canvas, const std::string &title, const std::vector<std::string> &items,
                    unsigned int x, unsigned int y, unsigned int width, unsigned int rows) const
    {
        draw(canvas, fit(title + " (" + std::to_string(items.size()) + ")", width), x, y, titleStyle);

        for (unsigned int i = 0; i < items.size() && i < rows; ++i)
        {
            draw(canvas, fit(items[i], width), x, y + 2 + i, textStyle);
        }

        if (items.size() > rows)
        {
            draw(canvas, "+ " + std::to_string(items.size() - rows) + " mas", x, y + 2 + rows, mutedStyle);
        }
    }

public:
    CommunityView()
        : userField("communityUser", "ID de usuario", 6, 24)
    {
        titleStyle.foreground = ANSI::Color::BrightMagenta;
        titleStyle.bold = true;

        textStyle.foreground = ANSI::Color::White;
        mutedStyle.foreground = ANSI::Color::BrightBlack;

        ANSI::Style normal;
        normal.foreground = ANSI::Color::White;
        normal.background = ANSI::Background::Default;

        ANSI::Style hover;
        hover.foreground = ANSI::Color::BrightWhite;
        hover.background = ANSI::Background::Magenta;
        hover.bold = true;

        backButton = Button("BACK", Point(2, 1), normal, hover);
    }

    void render(Canvas &canvas)
    {
        const Size size = canvas.getSize();

        backButton.updatePosition(Point(2, 1));
        backButton.render(canvas);

        draw(canvas, "COMUNIDADES DE COLABORACION", 14, 2, titleStyle);
        draw(canvas, "Consultar usuario por ID:", 2, 5, mutedStyle);

        if (size.height > 10 && size.width > 54)
        {
            userField.render(canvas, Point(29, 4));
        }

        const std::size_t number = communityVM.getCommunityNumber();

        draw(canvas,
             "USUARIO " + std::to_string(communityVM.getUserId()) + ": " + communityVM.getUsername() +
                 (number > 0 ? "   |   COMUNIDAD #" + std::to_string(number) : ""),
             2, 8, textStyle);

        const unsigned int rows = size.height > 26 ? size.height - 24 : 2;
        const unsigned int columnWidth = size.width > 10 ? (size.width - 4) / 3 : 1;

        drawColumn(canvas, "REPOSITORIOS", communityVM.getRepositories(), 2, 10, columnWidth - 1, rows);
        drawColumn(canvas, "COLABORADORES", communityVM.getDirectCollaborators(), 2 + columnWidth, 10, columnWidth - 1, rows);
        drawColumn(canvas, "INDIRECTOS", communityVM.getIndirectCollaborators(), 2 + 2 * columnWidth, 10, columnWidth - 1, rows);

        const std::vector<Community> &communities = communityVM.getCommunities();

        unsigned int y = 14 + rows;

        draw(canvas, "COMPONENTES CONEXAS: " + std::to_string(communities.size()), 2, y, titleStyle);
        y += 2;

        for (std::size_t i = 0; i < communities.size() && y + 2 < size.height; ++i, ++y)
        {
            draw(canvas,
                 "Comunidad #" + std::to_string(i + 1) + ": " +
                     std::to_string(communities[i].userIds.size()) + " usuarios, " +
                     std::to_string(communities[i].repositoryIds.size()) + " repositorios",
                 2, y, textStyle);
        }
    }

    void handle(const Event &event, NavigationStack &ns)
    {
        if (event.type == EventType::MouseDown)
        {
            if (userField.contains(Point(event.mouseX, event.mouseY)))
            {
                userField.focus();
            }
            else
            {
                userField.blur();
            }
        }

        userField.handle(event);
        communityVM.setQuery(userField.getValue());

        bool goBack = false;

        backButton.onClick(event, [&goBack]() { goBack = true; });

        if (goBack)
        {
            ns.pop();
            return;
        }
    }
};
