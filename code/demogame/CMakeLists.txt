nebula_begin_app(nebula-demo windowed)

fips_dir(.)
    fips_files(
        main.cc
        demogamefeatureunit.h
        demogamefeatureunit.cc
        gamestatemanager.h
        gamestatemanager.cc
    )

    fips_dir(managers)
        fips_files(
			aimanager.h
			aimanager.cc
            playermanager.h
            playermanager.cc
            inputmanager.h
            inputmanager.cc
            movementmanager.h
            movementmanager.cc
            navdemomanager.h
            navdemomanager.cc
        )

    fips_dir(properties)
        nebula_idl_compile(
            input.json
            movement.json
            spaceship.json
        )

fips_deps(foundation application graphicsfeature physicsfeature audiofeature navigationfeature render resource dynui neweditor editorassets)
target_include_directories(nebula-demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
nebula_end_app()
