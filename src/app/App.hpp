#pragma once

#include "src/app/repositories/Database.hpp"
#include "src/db/EntityGenerator.hpp"
#include "src/db/DatabaseExporter.hpp"

// Engine
#include "src/engine/rendering/Canvas.hpp"
#include "src/engine/input/InputSystem.hpp"
#include "src/engine/navigation/NavigationStack.hpp"
#include "src/engine/terminal/Terminal.hpp"

// Views
#include "src/app/views/WelcomeView.hpp"

struct App
{
private:
    Terminal terminal;
    Canvas canvas = Canvas(terminal.getSize());
    InputSystem is;

    NavigationStack ns = NavigationStack(WelcomeView());

    // Retorna una referencia a la vista actual en la pila.
    AnyView& currentView()
    {
        return ns.current();
    }

    // Generador de datos aleatorios
    void generateData()
    {
        EntityGenerator generator;

        EntityGenerator::Config config;
        config.users = 100'000;
        config.organizations = 100;
        config.news = 100;
        config.records = 10'000;
        config.commentsPerDiscussion = 100;

        MockDatabase db = generator.generate(config);

        DatabaseExporter::saveAll(db);
    }

public:
    App()
    {
        generateData();

        Database& db = Database::instance();
    }

    void run()
    {
        terminal.clear();

        while (true)
        {
            currentView().render(canvas);
            canvas.show();

            const Event event = is.poll();

            if (event.type == EventType::None)
            {
                continue;
            }

            if (event.key == Key::Escape)
            {
                return;
            }

            currentView().handle(event, ns);
            canvas.clear();
        }
    }
};