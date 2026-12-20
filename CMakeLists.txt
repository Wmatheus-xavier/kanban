cmake_minimum_required(VERSION 3.14)
project(kanban)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
        ftxui
        GIT_REPOSITORY https://github.com/ArthurSonzogni/FTXUI.git
        GIT_TAG v5.0.0
)
FetchContent_MakeAvailable(ftxui)

add_executable(kanban
        main.cpp

        dominio/dominios.cpp
        dominio/dominios.h

        entidades/entidades.cpp
        entidades/entidades.h

        interfaces/interfaces.h

        utilitarios/utilitarios.cpp
        utilitarios/utilitarios.h

        servicos/servicos_usuarios.cpp
        servicos/servicos_usuarios.h
        servicos/servicos_projetos.cpp
        servicos/servicos_projetos.h
        servicos/servicos_quadros.cpp
        servicos/servicos_quadros.h
        servicos/servicos_cartoes.cpp
        servicos/servicos_cartoes.h
        servicos/seguranca.cpp
        servicos/seguranca.h
        servicos/json.cpp
        servicos/json.h
        servicos/audit_log.cpp
        servicos/audit_log.h
        servicos/persistencia.cpp
        servicos/persistencia.h

        apresentacao/apresentacao_usuarios.cpp
        apresentacao/apresentacao_usuarios.h
        apresentacao/apresentacao_projetos.cpp
        apresentacao/apresentacao_projetos.h
        apresentacao/apresentacao_quadros.cpp
        apresentacao/apresentacao_quadros.h
        apresentacao/apresentacao_cartoes.cpp
        apresentacao/apresentacao_cartoes.h
        apresentacao/tema.h
        apresentacao/componentes.h
        apresentacao/onboarding.cpp
        apresentacao/onboarding.h
        apresentacao/tui_app.cpp
        apresentacao/tui_app.h

        teste/teste_fumaca.cpp
        teste/teste_fumaca.h
)

target_include_directories(kanban PRIVATE
        ${CMAKE_SOURCE_DIR}
)

target_compile_options(kanban PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra>
)

target_link_libraries(kanban PRIVATE
        ftxui::screen
        ftxui::dom
        ftxui::component
)
