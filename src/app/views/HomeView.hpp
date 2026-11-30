#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <optional>
#include <algorithm>

#include "src/app/viewmodels/HomeViewModel.hpp"

// Motor
#include "src/engine/ui/Button.hpp"
#include "src/engine/ui/Link.hpp"
#include "src/engine/ui/InputField.hpp"
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/rendering/draw_tools.hpp"
#include "src/engine/input/Event.hpp"
#include "src/engine/navigation/NavigationStack.hpp"

// Vistas
#include "src/app/views/RepositoryView.hpp"

using std::string;
using std::vector;
using std::uint64_t;
using std::optional;
using std::size_t;
struct HomeView
{
private:
    HomeViewModel homeVM;

    InputField searchField;
    InputField userField;
    InputField minStarsField;
    InputField minForksField;

    Button allVisibilityButton;
    Button publicVisibilityButton;
    Button privateVisibilityButton;

    Button starsSortButton;
    Button forksSortButton;
    Button dateSortButton;

    Button clearUserButton;

    vector<Link> repositoryLinks;
    vector<Link> userSuggestionLinks;

    uint64_t linksVersion = UINT64_MAX;
    string suggestionsQuery;

    uint64_t selectedRepositoryId = 0;
    size_t firstRepositoryIndex = 0;
    size_t renderedRepositoryCount = 0;

    ANSI::Style frameStyle;
    ANSI::Style panelStyle;
    ANSI::Style titleStyle;
    ANSI::Style subtitleStyle;
    ANSI::Style textStyle;
    ANSI::Style mutedStyle;
    ANSI::Style accentStyle;
    ANSI::Style activeStyle;
    ANSI::Style inactiveStyle;
    ANSI::Style hoverStyle;
    ANSI::Style selectedStyle;

    struct Layout
    {
        unsigned int width;
        unsigned int height;

        unsigned int contentX;
        unsigned int contentWidth;

        unsigned int panelX;
        unsigned int panelWidth;

        unsigned int headerY;
        unsigned int searchY;
        unsigned int resultsY;
        unsigned int repositoryY;

        unsigned int footerY;
    };

private:
    static optional<uint64_t> parseId(const string& text)
    {
        if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
        {
            return std::nullopt;
        }

        try
        {
            return static_cast<uint64_t>(std::stoull(text));
        }
        catch (...)
        {
            return std::nullopt;
        }
    }

    static int parseNumber(const string& text)
    {
        if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
        {
            return 0;
        }

        try
        {
            return std::stoi(text);
        }
        catch (...)
        {
            return 0;
        }
    }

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

    Layout getLayout(const Canvas& canvas) const
    {
        const Size size = canvas.getSize();

        const unsigned int width = size.width;
        const unsigned int height = size.height;

        const unsigned int panelWidth = DTool::proportionalWidth(width, 29, 30, 38);
        const unsigned int panelX = width > panelWidth + 3 ? width - panelWidth - 2 : 0;

        const unsigned int contentX = 3;
        const unsigned int contentWidth = panelX > contentX + 3 ? panelX - contentX - 3 : 0;

        const unsigned int headerY = 3;
        const unsigned int searchY = 7;
        const unsigned int resultsY = 11;
        const unsigned int repositoryY = 13;
        const unsigned int footerY = height >= 2 ? height - 2 : 0;

        return {
            width,
            height,
            contentX,
            contentWidth,
            panelX,
            panelWidth,
            headerY,
            searchY,
            resultsY,
            repositoryY,
            footerY
        };
    }

    void drawFrame(Canvas& canvas, const Layout& layout) const
    {
        if (layout.width < 2 || layout.height < 2)
        {
            return;
        }

        canvas.drawUTF8("╭" + horizontalLine(layout.width - 2) + "╮", {0, 0}, frameStyle);

        for (unsigned int y = 1; y < layout.height - 1; y++)
        {
            canvas.drawUTF8("│", {0, y}, frameStyle);
            canvas.drawUTF8("│", {layout.width - 1, y}, frameStyle);
        }

        canvas.drawUTF8("╰" + horizontalLine(layout.width - 2) + "╯", {0, layout.height - 1}, frameStyle);
    }

    void drawHeader(Canvas& canvas, const Layout& layout) const
    {
        canvas.drawUTF8("GITHUB CONSOLE", {layout.contentX, layout.headerY}, accentStyle);

        canvas.drawUTF8(
            "Explorar repositorios",
            {layout.contentX, layout.headerY + 2},
            titleStyle
        );

        if (layout.contentWidth > 35)
        {
            canvas.drawUTF8(
                "Encuentra proyectos por nombre, contenido y propietario",
                {layout.contentX, layout.headerY + 3},
                mutedStyle
            );
        }
    }

    void drawSearchBar(Canvas& canvas, const Layout& layout)
    {
        if (layout.contentWidth < 10)
        {
            return;
        }

        canvas.drawUTF8("BUSCAR REPOSITORIOS", {layout.contentX, layout.searchY - 1}, mutedStyle);

        searchField.updateWidth(layout.contentWidth);
        searchField.render(canvas, {layout.contentX, layout.searchY});
    }

    void updateRepositoryLinks()
    {
        const vector<RepositoryEntity>& repositories = homeVM.getRepositories();

        repositoryLinks.clear();

        for (const RepositoryEntity& repository : repositories)
        {
            repositoryLinks.emplace_back(repository.name, std::to_string(repository.id));
        }

        linksVersion = homeVM.getVersion();
    }

    void updateUserSuggestionLinks()
    {
        const string& query = homeVM.getUserSearchQuery();

        if (suggestionsQuery == query)
        {
            return;
        }

        suggestionsQuery = query;

        userSuggestionLinks.clear();

        const vector<UserEntity>& suggestions = homeVM.getUserSuggestions();

        for (const UserEntity& user : suggestions)
        {
            userSuggestionLinks.emplace_back(user.username, std::to_string(user.id));
        }
    }

    void synchronizeSelection(size_t visibleCapacity)
    {
        const vector<RepositoryEntity>& repositories = homeVM.getRepositories();

        if (repositories.empty())
        {
            selectedRepositoryId = 0;
            firstRepositoryIndex = 0;
            return;
        }

        size_t selectedIndex = 0;
        bool found = false;

        for (size_t i = 0; i < repositories.size(); i++)
        {
            if (repositories[i].id == selectedRepositoryId)
            {
                selectedIndex = i;
                found = true;
                break;
            }
        }

        if (!found)
        {
            selectedRepositoryId = repositories.front().id;
            selectedIndex = 0;
        }

        if (visibleCapacity == 0)
        {
            firstRepositoryIndex = selectedIndex;
            return;
        }

        if (selectedIndex < firstRepositoryIndex)
        {
            firstRepositoryIndex = selectedIndex;
        }
        else if (selectedIndex >= firstRepositoryIndex + visibleCapacity)
        {
            firstRepositoryIndex = selectedIndex - visibleCapacity + 1;
        }

        const size_t maxFirstIndex = repositories.size() > visibleCapacity
            ? repositories.size() - visibleCapacity
            : 0;

        if (firstRepositoryIndex > maxFirstIndex)
        {
            firstRepositoryIndex = maxFirstIndex;
        }
    }

    void moveSelection(int direction)
    {
        const vector<RepositoryEntity>& repositories = homeVM.getRepositories();

        if (repositories.empty())
        {
            selectedRepositoryId = 0;
            return;
        }

        size_t selectedIndex = 0;

        for (size_t i = 0; i < repositories.size(); i++)
        {
            if (repositories[i].id == selectedRepositoryId)
            {
                selectedIndex = i;
                break;
            }
        }

        if (direction < 0 && selectedIndex > 0)
        {
            selectedIndex--;
        }
        else if (direction > 0 && selectedIndex + 1 < repositories.size())
        {
            selectedIndex++;
        }

        selectedRepositoryId = repositories[selectedIndex].id;
    }

    void drawRepository(Canvas& canvas, const RepositoryEntity& repository, unsigned int y, const Layout& layout, Link& repositoryLink,size_t rankingPosition,
        bool selected) const
    {
        const unsigned int x = layout.contentX;

        canvas.drawUTF8(selected ? ">" : "◆",
    {x, y},
    selected ? selectedStyle : accentStyle);

        repositoryLink.render(canvas, {x + 3, y});

        const unsigned int nameWidth = textWidth(repository.name);

        const string visibility = repository.isPublic ? "PUBLICO" : "PRIVADO";

        canvas.drawUTF8(
            visibility,
            {x + 4 + nameWidth + 2, y},
            mutedStyle
        );

        canvas.drawUTF8(repository.about, {x + 3, y + 1}, textStyle);

        const string stars ="#" + std::to_string(rankingPosition) + "  ★ " + std::to_string(repository.stars);
        const string forks = "⑂ " + std::to_string(repository.forks);

        canvas.drawUTF8(stars, {x + 3, y + 3}, accentStyle);

        canvas.drawUTF8(
            forks,
            {x + 3 + textWidth(stars) + 3, y + 3},
            mutedStyle
        );

        canvas.drawUTF8(
            horizontalLine(layout.contentWidth),
            {x, y + 4},
            frameStyle
        );
    }

    void drawRepositories(Canvas& canvas, const Layout& layout)
    {
        if (layout.contentWidth < 10)
        {
            return;
        }

        const vector<RepositoryEntity>& repositories = homeVM.getRepositories();
        
        size_t visibleCapacity = 0;

        for (unsigned int y = layout.repositoryY; y + 4 < layout.footerY; y += 6)
        {
            visibleCapacity++;
        }

         synchronizeSelection(visibleCapacity);
        renderedRepositoryCount = 0;

        const string title = !homeVM.isSearching() && homeVM.getSortOrder() == RepositorySort::Stars
            ? "RANKING POR ESTRELLAS"
            : "RESULTADOS";

        canvas.drawUTF8(title, {layout.contentX, layout.resultsY}, accentStyle);

        const string count = std::to_string(homeVM.getResultCount()) + " repositorios";

        canvas.drawUTF8(
            count,
            {
                layout.contentX + layout.contentWidth - textWidth(count),
                layout.resultsY
            },
            mutedStyle
        );

        if (repositories.empty())
        {
            const string message = homeVM.isSearching()
                ? "No se encontraron repositorios"
                : "No hay repositorios que coincidan con los filtros";

            canvas.drawUTF8(message, {layout.contentX, layout.repositoryY + 2}, mutedStyle);

            return;
        }

        unsigned int y = layout.repositoryY;

        for (unsigned int i = 0; i < repositories.size() && i < repositoryLinks.size(); i++)
        {
            if (y + 4 >= layout.footerY)
            {
                break;
            }

            drawRepository(canvas, repositories[i], y, layout, repositoryLinks[i], i + 1,
                repositories[i].id == selectedRepositoryId);
            renderedRepositoryCount++;
            y += 6;
        }
    }

    void drawSidebar(Canvas& canvas, const Layout& layout)
    {
        if (layout.panelWidth < 20 || layout.panelX == 0)
        {
            return;
        }

        for (unsigned int y = 1; y < layout.height - 1; y++)
        {
            canvas.drawUTF8("│", {layout.panelX, y}, panelStyle);
        }

        const unsigned int x = layout.panelX + 3;
        const unsigned int panelContentWidth = layout.panelWidth - 6;

        canvas.drawUTF8("FILTROS", {x, 3}, accentStyle);

        // Usuario
        canvas.drawUTF8("PROPIETARIO", {x, 5}, mutedStyle);

        userField.updateWidth(panelContentWidth);
        userField.render(canvas, {x, 6});

        // Sugerencias
        canvas.drawUTF8("SUGERENCIAS", {x, 10}, mutedStyle);

        const vector<UserEntity>& suggestions = homeVM.getUserSuggestions();

        if (!homeVM.getUserSearchQuery().empty())
        {
            if (suggestions.empty())
            {
                canvas.drawUTF8("Sin coincidencias", {x, 11}, mutedStyle);
            }
            else
            {
                for (unsigned int i = 0; i < suggestions.size() && i < 5; i++)
                {
                    if (i < userSuggestionLinks.size())
                    {
                        canvas.drawUTF8("›", {x, 11 + i}, accentStyle);

                        userSuggestionLinks[i].render(canvas, {x + 2, 11 + i});
                    }
                }
            }
        }
        else
        {
            canvas.drawUTF8("Escribe un username", {x, 11}, mutedStyle);
        }

        // Usuario seleccionado
        if (homeVM.hasSelectedUser())
        {
            const UserEntity& user = *homeVM.getSelectedUser();

            canvas.drawUTF8("SELECCIONADO", {x, 17}, mutedStyle);
            canvas.drawUTF8("@" + user.username, {x, 18}, selectedStyle);

            clearUserButton.updatePosition({x + panelContentWidth - 8, 18});
            clearUserButton.render(canvas);
        }

        // Visibilidad
        canvas.drawUTF8("VISIBILIDAD", {x, 21}, mutedStyle);

        allVisibilityButton.updatePosition({x, 22});
        publicVisibilityButton.updatePosition({x + 8, 22});
        privateVisibilityButton.updatePosition({x + 18, 22});

        allVisibilityButton.render(canvas);
        publicVisibilityButton.render(canvas);
        privateVisibilityButton.render(canvas);

        // Estrellas
        canvas.drawUTF8("ESTRELLAS MIN.", {x, 26}, mutedStyle);

        minStarsField.updateWidth(panelContentWidth);
        minStarsField.render(canvas, {x, 27});

        // Forks
        canvas.drawUTF8("FORKS MIN.", {x, 31}, mutedStyle);

        minForksField.updateWidth(panelContentWidth);
        minForksField.render(canvas, {x, 32});

        // Ordenamiento
        canvas.drawUTF8("ORDENAR POR", {x, 36}, mutedStyle);

        starsSortButton.updatePosition({x, 37});
        forksSortButton.updatePosition({x + 9, 37});
        dateSortButton.updatePosition({x + 18, 37});

        starsSortButton.render(canvas);
        forksSortButton.render(canvas);
        dateSortButton.render(canvas);
    }

    void updateButtonStyles()
    {
        ANSI::Style normal = inactiveStyle;
        ANSI::Style active = activeStyle;

        const RepositoryVisibility visibility = homeVM.getVisibilityFilter();

        allVisibilityButton.setStyles(
            visibility == RepositoryVisibility::All ? active : normal,
            hoverStyle
        );

        publicVisibilityButton.setStyles(
            visibility == RepositoryVisibility::Public ? active : normal,
            hoverStyle
        );

        privateVisibilityButton.setStyles(
            visibility == RepositoryVisibility::Private ? active : normal,
            hoverStyle
        );

        const RepositorySort sort = homeVM.getSortOrder();

        starsSortButton.setStyles(
            sort == RepositorySort::Stars ? active : normal,
            hoverStyle
        );

        forksSortButton.setStyles(
            sort == RepositorySort::Forks ? active : normal,
            hoverStyle
        );

        dateSortButton.setStyles(
            sort == RepositorySort::CreationDate ? active : normal,
            hoverStyle
        );
    }

public:
    HomeView()
        : searchField("repositorySearch", "Buscar por nombre o palabras clave...", 64, 50),
          userField("userSearch", "Buscar username...", 32, 30),
          minStarsField("minStars", "0", 9, 30),
          minForksField("minForks", "0", 9, 30)
    {
        frameStyle.foreground = ANSI::Color::BrightBlack;

        panelStyle.foreground = ANSI::Color::BrightBlack;

        titleStyle.foreground = ANSI::Color::BrightWhite;
        titleStyle.bold = true;

        subtitleStyle.foreground = ANSI::Color::BrightBlack;

        textStyle.foreground = ANSI::Color::White;

        mutedStyle.foreground = ANSI::Color::BrightBlack;

        accentStyle.foreground = ANSI::Color::BrightGreen;
        accentStyle.bold = true;

        selectedStyle.foreground = ANSI::Color::Green;
        selectedStyle.bold = true;

        activeStyle.foreground = ANSI::Color::Black;
        activeStyle.background = ANSI::Background::Green;
        activeStyle.bold = true;

        inactiveStyle.foreground = ANSI::Color::White;
        inactiveStyle.background = ANSI::Background::Black;

        hoverStyle.foreground = ANSI::Color::BrightWhite;
        hoverStyle.background = ANSI::Background::Green;
        hoverStyle.bold = true;

        ANSI::Style normal;
        normal.foreground = ANSI::Color::White;
        normal.background = ANSI::Background::Black;

        ANSI::Style hover;
        hover.foreground = ANSI::Color::Black;
        hover.background = ANSI::Background::Green;
        hover.bold = true;

        allVisibilityButton = Button("Todos", {0, 0}, normal, hover);
        publicVisibilityButton = Button("Publico", {0, 0}, normal, hover);
        privateVisibilityButton = Button("Privado", {0, 0}, normal, hover);

        starsSortButton = Button("★ Stars", {0, 0}, normal, hover);
        forksSortButton = Button("⑂ Forks", {0, 0}, normal, hover);
        dateSortButton = Button("Fecha", {0, 0}, normal, hover);

        clearUserButton = Button("X", {0, 0}, normal, hover);

        updateButtonStyles();
    }

    void render(Canvas& canvas)
    {
        const Layout layout = getLayout(canvas);

        if (layout.width < 60 || layout.height < 20)
        {
            canvas.drawUTF8("La ventana es demasiado pequena", {2, 2}, accentStyle);
            return;
        }

        if (linksVersion != homeVM.getVersion())
        {
            updateRepositoryLinks();
        }

        updateUserSuggestionLinks();
        updateButtonStyles();

        drawFrame(canvas, layout);
        drawHeader(canvas, layout);
        drawSearchBar(canvas, layout);
        drawRepositories(canvas, layout);
        drawSidebar(canvas, layout);

        const string footer = "GITHUB CONSOLE  |  Explorador de repositorios";

        canvas.drawUTF8(
            footer,
            {3, layout.footerY},
            mutedStyle
        );
    }

    void handle(const Event& event, NavigationStack& ns)
    {
        if (event.type == EventType::Key)
        {
            const bool fieldFocused = searchField.focused() || userField.focused()
                || minStarsField.focused() || minForksField.focused();

            if (event.key == Key::Tab)
            {
                searchField.blur();
                userField.blur();
                minStarsField.blur();
                minForksField.blur();

                if (!fieldFocused)
                {
                    searchField.focus();
                }

                return;
            }

            if (!fieldFocused)
            {
                if (event.key == Key::Up)
                {
                    moveSelection(-1);
                    return;
                }

                if (event.key == Key::Down)
                {
                    moveSelection(1);
                    return;
                }

                if ((event.key == '+' || event.key == '=') && selectedRepositoryId != 0)
                {
                    homeVM.addStar(selectedRepositoryId);
                    return;
                }

                if (event.key == '-' && selectedRepositoryId != 0)
                {
                    homeVM.removeStar(selectedRepositoryId);
                    return;
                }

                if ((event.key == Key::CR || event.key == Key::LF) && selectedRepositoryId != 0)
                {
                    ns.push(RepositoryView(selectedRepositoryId));
                    return;
                }
            }
        }


        bool openRepository = false;
        uint64_t repositoryToOpen = 0;

        bool selectUser = false;
        uint64_t userToSelect = 0;

        bool clearUser = false;

        bool setAllVisibility = false;
        bool setPublicVisibility = false;
        bool setPrivateVisibility = false;

        bool setStarsSort = false;
        bool setForksSort = false;
        bool setDateSort = false;

        // Foco de los campos
        if (event.type == EventType::MouseDown)
        {
            const Point mousePosition(event.mouseX, event.mouseY);

            if (searchField.contains(mousePosition))
            {
                searchField.focus();
                userField.blur();
                minStarsField.blur();
                minForksField.blur();
            }
            else if (userField.contains(mousePosition))
            {
                userField.focus();
                searchField.blur();
                minStarsField.blur();
                minForksField.blur();
            }
            else if (minStarsField.contains(mousePosition))
            {
                minStarsField.focus();
                searchField.blur();
                userField.blur();
                minForksField.blur();
            }
            else if (minForksField.contains(mousePosition))
            {
                minForksField.focus();
                searchField.blur();
                userField.blur();
                minStarsField.blur();
            }
            else
            {
                searchField.blur();
                userField.blur();
                minStarsField.blur();
                minForksField.blur();
            }
        }

        // Búsqueda principal
        searchField.handle(event);
        homeVM.setSearchQuery(searchField.getValue());

        // Búsqueda de usuarios
        userField.handle(event);
        homeVM.setUserSearchQuery(userField.getValue());

        // Filtros numéricos
        minStarsField.handle(event);
        homeVM.setMinStars(parseNumber(minStarsField.getValue()));

        minForksField.handle(event);
        homeVM.setMinForks(parseNumber(minForksField.getValue()));

        // Botones de visibilidad
        allVisibilityButton.onClick(event, [&setAllVisibility]()
        {
            setAllVisibility = true;
        });

        publicVisibilityButton.onClick(event, [&setPublicVisibility]()
        {
            setPublicVisibility = true;
        });

        privateVisibilityButton.onClick(event, [&setPrivateVisibility]()
        {
            setPrivateVisibility = true;
        });

        // Botones de ordenamiento
        starsSortButton.onClick(event, [&setStarsSort]()
        {
            setStarsSort = true;
        });

        forksSortButton.onClick(event, [&setForksSort]()
        {
            setForksSort = true;
        });

        dateSortButton.onClick(event, [&setDateSort]()
        {
            setDateSort = true;
        });

        // Quitar usuario seleccionado
        clearUserButton.onClick(event, [&clearUser]()
        {
            clearUser = true;
        });

        for (size_t i = 0; i < repositoryLinks.size(); i++)
        {
            if (i < firstRepositoryIndex || i >= firstRepositoryIndex + renderedRepositoryCount)
            {
                continue;
            }

            repositoryLinks[i].handle(event, [&openRepository, &repositoryToOpen](const string& id)
            {
                if (const auto parsedId = parseId(id))
                {
                    openRepository = true;
                    repositoryToOpen = *parsedId;
                }
            });
        }

        // Selección de repositorios
        for (Link& repositoryLink : repositoryLinks)
        {
            repositoryLink.handle(event, [&openRepository, &repositoryToOpen](const string& id)
            {
                if (const auto parsedId = parseId(id))
                {
                    openRepository = true;
                    repositoryToOpen = *parsedId;
                }
            });
        }

        // Selección de sugerencias
        for (Link& suggestionLink : userSuggestionLinks)
        {
            suggestionLink.handle(event, [&selectUser, &userToSelect](const string& id)
            {
                if (const auto parsedId = parseId(id))
                {
                    selectUser = true;
                    userToSelect = *parsedId;
                }
            });
        }

        // Aplicar filtros
        if (setAllVisibility)
        {
            homeVM.setVisibilityFilter(RepositoryVisibility::All);
        }

        if (setPublicVisibility)
        {
            homeVM.setVisibilityFilter(RepositoryVisibility::Public);
        }

        if (setPrivateVisibility)
        {
            homeVM.setVisibilityFilter(RepositoryVisibility::Private);
        }

        if (setStarsSort)
        {
            homeVM.setSortOrder(RepositorySort::Stars);
        }

        if (setForksSort)
        {
            homeVM.setSortOrder(RepositorySort::Forks);
        }

        if (setDateSort)
        {
            homeVM.setSortOrder(RepositorySort::CreationDate);
        }

        if (clearUser)
        {
            homeVM.clearSelectedUser();
        }

        if (selectUser)
        {
            const vector<UserEntity>& suggestions = homeVM.getUserSuggestions();

            for (const UserEntity& user : suggestions)
            {
                if (user.id == userToSelect)
                {
                    homeVM.selectUser(user);
                    userField.setValue("");
                    userField.blur();
                    break;
                }
            }
        }

        if (openRepository)
        {
            ns.push(RepositoryView(repositoryToOpen));
            return;
        }
    }
};