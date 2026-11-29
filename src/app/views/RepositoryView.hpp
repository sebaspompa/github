#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>

#include "src/app/viewmodels/RepositoryViewModel.hpp"

// Motor
#include "src/engine/ui/Button.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

// Vistas
#include "src/app/views/CommitsView.hpp"
#include "src/app/views/IssuesView.hpp"
#include "src/app/views/PullRequestsView.hpp"
#include "src/app/views/DiscussionsView.hpp"

using std::string;
using std::vector;
using std::uint64_t;

struct RepositoryView
{
private:
    RepositoryViewModel repositoryVM;

    Button backButton;

    Button commitsButton;
    Button pullRequestsButton;
    Button issuesButton;
    Button discussionsButton;

    ANSI::Style frameStyle;
    ANSI::Style panelStyle;
    ANSI::Style titleStyle;
    ANSI::Style textStyle;
    ANSI::Style mutedStyle;
    ANSI::Style accentStyle;
    ANSI::Style activeStyle;
    ANSI::Style inactiveStyle;
    ANSI::Style hoverStyle;

    struct Layout
    {
        unsigned int width;
        unsigned int height;

        unsigned int contentX;
        unsigned int contentWidth;

        unsigned int headerY;
        unsigned int descriptionY;
        unsigned int ownerY;

        unsigned int statisticsY;
        unsigned int metadataY;

        unsigned int sectionsY;
        unsigned int buttonsY;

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

    Layout getLayout(const Canvas& canvas) const
    {
        const Size size = canvas.getSize();

        const unsigned int width = size.width;
        const unsigned int height = size.height;

        const unsigned int contentX = 4;
        const unsigned int contentWidth = width > 8 ? width - 8 : 0;

        const unsigned int headerY = 4;
        const unsigned int descriptionY = 7;
        const unsigned int ownerY = 9;

        const unsigned int statisticsY = 13;
        const unsigned int metadataY = 18;

        const unsigned int sectionsY = 23;
        const unsigned int buttonsY = 26;

        const unsigned int footerY = height >= 2 ? height - 2 : 0;

        return {
            width,
            height,
            contentX,
            contentWidth,
            headerY,
            descriptionY,
            ownerY,
            statisticsY,
            metadataY,
            sectionsY,
            buttonsY,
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

    void drawHeader(Canvas& canvas, const Layout& layout) const
    {
        const RepositoryEntity& repository = repositoryVM.getRepository();

        canvas.drawUTF8(
            "GITHUB CONSOLE",
            {layout.contentX, 2},
            accentStyle
        );

        canvas.drawUTF8(
            repository.name,
            {layout.contentX, layout.headerY},
            titleStyle
        );

        const string visibility = repositoryVM.getVisibility();

        const unsigned int visibilityX =
            layout.contentX + layout.contentWidth - textWidth(visibility);

        canvas.drawUTF8(
            visibility,
            {visibilityX, layout.headerY},
            accentStyle
        );

        const string about = repository.about.empty()
            ? "Este repositorio no tiene una descripcion."
            : repository.about;

        canvas.drawUTF8(
            truncateText(about, layout.contentWidth),
            {layout.contentX, layout.descriptionY},
            textStyle
        );

        string ownerName;

        if (repositoryVM.hasOwner())
        {
            ownerName = "@" + repositoryVM.getOwner().username;
        }
        else if (repositoryVM.hasOrganization())
        {
            ownerName = repositoryVM.getOrganization().name;
        }
        else
        {
            ownerName = "Propietario no disponible";
        }

        canvas.drawUTF8(
            "Propietario: " + ownerName,
            {layout.contentX, layout.ownerY},
            mutedStyle
        );
    }

    void drawStatistics(Canvas& canvas, const Layout& layout) const
    {
        const RepositoryEntity& repository = repositoryVM.getRepository();

        const unsigned int columnWidth = layout.contentWidth / 2;

        canvas.drawUTF8(
            "★  " + std::to_string(repository.stars) + " Stars",
            {layout.contentX, layout.statisticsY},
            accentStyle
        );

        canvas.drawUTF8(
            "⑂  " + std::to_string(repository.forks) + " Forks",
            {layout.contentX + columnWidth, layout.statisticsY},
            accentStyle
        );

        canvas.drawUTF8(
            horizontalLine(layout.contentWidth),
            {layout.contentX, layout.statisticsY + 2},
            frameStyle
        );
    }

    void drawMetadata(Canvas& canvas, const Layout& layout) const
    {
        const RepositoryEntity& repository = repositoryVM.getRepository();

        const unsigned int columnWidth = layout.contentWidth / 2;

        canvas.drawUTF8(
            "INFORMACION DEL REPOSITORIO",
            {layout.contentX, layout.metadataY},
            accentStyle
        );

        canvas.drawUTF8(
            "Lenguaje: " + repositoryVM.getLanguage(),
            {layout.contentX, layout.metadataY + 2},
            textStyle
        );

        canvas.drawUTF8(
            "Fecha: " + repositoryVM.getCreationDate(),
            {layout.contentX + columnWidth, layout.metadataY + 2},
            textStyle
        );

        canvas.drawUTF8(
            "ID: " + std::to_string(repository.id),
            {layout.contentX, layout.metadataY + 3},
            mutedStyle
        );

        if (repository.organizationId != 0)
        {
            canvas.drawUTF8(
                "Tipo: Organizacion",
                {layout.contentX + columnWidth, layout.metadataY + 3},
                mutedStyle
            );
        }
        else
        {
            canvas.drawUTF8(
                "Tipo: Personal",
                {layout.contentX + columnWidth, layout.metadataY + 3},
                mutedStyle
            );
        }

        canvas.drawUTF8(
            horizontalLine(layout.contentWidth),
            {layout.contentX, layout.metadataY + 5},
            frameStyle
        );
    }

    void drawSections(Canvas& canvas, const Layout& layout)
    {
        canvas.drawUTF8(
            "EXPLORAR REPOSITORIO",
            {layout.contentX, layout.sectionsY},
            accentStyle
        );

        const unsigned int columnWidth = layout.contentWidth / 2;

        const unsigned int leftX = layout.contentX;
        const unsigned int rightX = layout.contentX + columnWidth;

        const unsigned int firstY = layout.buttonsY;
        const unsigned int secondY = layout.buttonsY + 4;

        commitsButton.updatePosition({leftX, firstY});
        pullRequestsButton.updatePosition({rightX, firstY});

        issuesButton.updatePosition({leftX, secondY});
        discussionsButton.updatePosition({rightX, secondY});

        commitsButton.render(canvas);
        pullRequestsButton.render(canvas);

        issuesButton.render(canvas);
        discussionsButton.render(canvas);
    }

    void drawFooter(Canvas& canvas, const Layout& layout) const
    {
        canvas.drawUTF8(
            "GITHUB CONSOLE  |  Repository",
            {layout.contentX, layout.footerY},
            mutedStyle
        );
    }

public:
    RepositoryView(uint64_t repositoryId)
        : repositoryVM(repositoryId)
    {
        frameStyle.foreground = ANSI::Color::BrightBlack;

        panelStyle.foreground = ANSI::Color::BrightBlack;

        titleStyle.foreground = ANSI::Color::BrightWhite;
        titleStyle.bold = true;

        textStyle.foreground = ANSI::Color::White;

        mutedStyle.foreground = ANSI::Color::BrightBlack;

        accentStyle.foreground = ANSI::Color::BrightGreen;
        accentStyle.bold = true;

        activeStyle.foreground = ANSI::Color::Black;
        activeStyle.background = ANSI::Background::Green;
        activeStyle.bold = true;

        inactiveStyle.foreground = ANSI::Color::White;
        inactiveStyle.background = ANSI::Background::Black;

        hoverStyle.foreground = ANSI::Color::Black;
        hoverStyle.background = ANSI::Background::Green;
        hoverStyle.bold = true;

        ANSI::Style normal;
        normal.foreground = ANSI::Color::White;
        normal.background = ANSI::Background::Black;

        ANSI::Style hover;
        hover.foreground = ANSI::Color::Black;
        hover.background = ANSI::Background::Green;
        hover.bold = true;

        backButton = Button(
            "< Volver",
            {0, 0},
            normal,
            hover
        );

        commitsButton = Button(
            "Commits",
            {0, 0},
            normal,
            hover
        );

        pullRequestsButton = Button(
            "Pull Requests",
            {0, 0},
            normal,
            hover
        );

        issuesButton = Button(
            "Issues",
            {0, 0},
            normal,
            hover
        );

        discussionsButton = Button(
            "Discussions",
            {0, 0},
            normal,
            hover
        );
    }

    void render(Canvas& canvas)
    {
        const Layout layout = getLayout(canvas);

        if (layout.width < 60 || layout.height < 36)
        {
            canvas.drawUTF8(
                "La ventana es demasiado pequena",
                {2, 2},
                accentStyle
            );

            return;
        }

        drawFrame(canvas, layout);

        if (!repositoryVM.hasRepository())
        {
            canvas.drawUTF8(
                "No se encontro el repositorio solicitado.",
                {layout.contentX, 5},
                accentStyle
            );

            backButton.updatePosition({layout.contentX, 8});
            backButton.render(canvas);

            return;
        }

        backButton.updatePosition({layout.contentX, 2});
        backButton.render(canvas);

        drawHeader(canvas, layout);
        drawStatistics(canvas, layout);
        drawMetadata(canvas, layout);
        drawSections(canvas, layout);
        drawFooter(canvas, layout);
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        bool goBack = false;

        bool openCommits = false;
        bool openPullRequests = false;
        bool openIssues = false;
        bool openDiscussions = false;

        backButton.onClick(event, [&goBack]()
        {
            goBack = true;
        });

        if (goBack)
        {
            ns.pop();
            return;
        }

        if (!repositoryVM.hasRepository())
        {
            return;
        }

        commitsButton.onClick(event, [&openCommits]()
        {
            openCommits = true;
        });

        pullRequestsButton.onClick(event, [&openPullRequests]()
        {
            openPullRequests = true;
        });

        issuesButton.onClick(event, [&openIssues]()
        {
            openIssues = true;
        });

        discussionsButton.onClick(event, [&openDiscussions]()
        {
            openDiscussions = true;
        });

        if (openCommits)
        {
            ns.push(CommitsView(repositoryVM.getRepository().id));
        }

        if (openPullRequests)
        {
            ns.push(PullRequestsView(repositoryVM.getRepository().id));
        }

        if (openIssues)
        {
            ns.push(IssuesView(repositoryVM.getRepository().id));
        }

        if (openDiscussions)
        {
            ns.push(DiscussionsView(repositoryVM.getRepository().id));
        }
    }
};