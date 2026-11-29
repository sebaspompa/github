#pragma once

#include <string>

#include "src/engine/ui/Button.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"
#include "src/app/views/HomeView.hpp"

using std::string;

struct WelcomeView
{
private:
    Button enterButton;

    ANSI::Style backgroundStyle;
    ANSI::Style logoGreenStyle;
    ANSI::Style logoBlackStyle;
    ANSI::Style descriptionStyle;
    ANSI::Style footerTitleStyle;
    ANSI::Style footerNamesStyle;
    ANSI::Style buttonNormal;
    ANSI::Style buttonHover;

    struct Layout
    {
        unsigned int width;
        unsigned int height;
        unsigned int logoY;
        unsigned int descriptionY;
        unsigned int buttonY;
        unsigned int footerTitleY;
        unsigned int footerNamesY;
    };

    Layout getLayout(const Canvas& canvas) const
    {
        const Size size = canvas.getSize();
        const unsigned int contentHeight = 22;
        const unsigned int centerY = DTool::centerY(size.height, contentHeight, 2);

        return {
            size.width,
            size.height,
            DTool::offsetY(centerY, 3),
            DTool::offsetY(centerY, 10),
            DTool::offsetY(centerY, 16),
            size.height > 4 ? size.height - 4 : 0,
            size.height > 2 ? size.height - 2 : 0
        };
    }

    void drawBackground(Canvas& canvas, const Layout& layout) const
    {
        const string line(layout.width, ' ');

        for (unsigned int y = 0; y < layout.height; y++)
        {
            canvas.drawUTF8(line, {0, y}, backgroundStyle);
        }
    }

    void drawLogo(Canvas& canvas, const Layout& layout) const
    {
        const unsigned int centerX = layout.width / 2;
        const unsigned int startX = DTool::centerRegion(layout.width, 6);
        const unsigned int startY = layout.logoY;

        const string hat = "[————]";
        const string eyes = "◉  ◉";
        const string mouthCenter = "◡◠◠◡";

        // Sombrero.
        canvas.drawUTF8(hat, {startX, startY}, logoGreenStyle);

        // Ojos.
        canvas.drawUTF8(eyes, {centerX - 2, startY + 1}, logoBlackStyle);

        // Boca: extremos verdes y centro negro.
        canvas.drawUTF8("◠", {startX, startY + 2}, logoGreenStyle);
        canvas.drawUTF8(mouthCenter, {startX + 1, startY + 2}, logoBlackStyle);
        canvas.drawUTF8("◠", {startX + 5, startY + 2}, logoGreenStyle);
    }

    void drawDescription(Canvas& canvas, const Layout& layout) const
    {
        const string line1 = "Una simulacion de GitHub enfocada en la consulta";
        const string line2 = "eficiente de grandes volumenes de informacion.";

        if (layout.width < line1.size() + 4 ||
            !DTool::isValidY(layout.descriptionY, layout.height) ||
            !DTool::isValidY(layout.descriptionY + 1, layout.height))
        {
            return;
        }

        canvas.drawUTF8(
            line1,
            DTool::canvasCenteredPosition(canvas, line1, layout.descriptionY),
            descriptionStyle
        );

        canvas.drawUTF8(
            line2,
            DTool::canvasCenteredPosition(canvas, line2, layout.descriptionY + 1),
            descriptionStyle
        );
    }

    void drawButton(Canvas& canvas, const Layout& layout)
    {
        if (!DTool::isValidY(layout.buttonY, layout.height))
        {
            return;
        }

        const string buttonText = "Entrar al proyecto";
        const unsigned int buttonX = DTool::centerRegion(layout.width, buttonText.size());

        enterButton.updatePosition({buttonX, layout.buttonY});
        enterButton.render(canvas);
    }

    void drawFooter(Canvas& canvas, const Layout& layout) const
    {
        if (!DTool::isValidY(layout.footerTitleY, layout.height) ||
            !DTool::isValidY(layout.footerNamesY, layout.height))
        {
            return;
        }

        const string title = "EQUIPO DE DESARROLLO";
        const string names = "Sebastian Pompa  _  Martin Robles  _  Daryl Alejandro";

        if (names.size() + 2 > layout.width)
        {
            return;
        }

        canvas.drawUTF8(
            title,
            DTool::canvasCenteredPosition(canvas, title, layout.footerTitleY),
            footerTitleStyle
        );

        canvas.drawUTF8(
            names,
            DTool::canvasCenteredPosition(canvas, names, layout.footerNamesY),
            footerNamesStyle
        );
    }

public:
    WelcomeView()
    {
        // Fondo.
        backgroundStyle.foreground = ANSI::Color::Black;
        backgroundStyle.background = ANSI::Background::White;

        // Logo.
        logoGreenStyle.foreground = ANSI::Color::Green;
        logoGreenStyle.background = ANSI::Background::White;
        logoGreenStyle.bold = true;

        logoBlackStyle.foreground = ANSI::Color::Black;
        logoBlackStyle.background = ANSI::Background::White;
        logoBlackStyle.bold = true;

        // Descripcion.
        descriptionStyle.foreground = ANSI::Color::BrightBlack;
        descriptionStyle.background = ANSI::Background::White;

        // Footer.
        footerTitleStyle.foreground = ANSI::Color::BrightBlack;
        footerTitleStyle.background = ANSI::Background::White;
        footerTitleStyle.bold = true;

        footerNamesStyle.foreground = ANSI::Color::BrightBlack;
        footerNamesStyle.background = ANSI::Background::White;

        // Boton.
        buttonNormal.foreground = ANSI::Color::White;
        buttonNormal.background = ANSI::Background::Black;
        buttonNormal.bold = true;

        buttonHover.foreground = ANSI::Color::White;
        buttonHover.background = ANSI::Background::Green;
        buttonHover.bold = true;

        enterButton = Button("Entrar al proyecto", {0, 0}, buttonNormal, buttonHover);
    }

    void render(Canvas& canvas)
    {
        const Layout layout = getLayout(canvas);

        drawBackground(canvas, layout);
        drawLogo(canvas, layout);
        drawDescription(canvas, layout);
        drawButton(canvas, layout);
        drawFooter(canvas, layout);
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        bool enter = false;

        enterButton.onClick(event, [&enter]()
        {
            enter = true;
        });

        if (enter)
        {
            ns.push(HomeView());
            return;
        }
    }
};
