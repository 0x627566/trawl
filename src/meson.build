config = configure_file(
    input: 'config.hpp.in',
    output: 'config.hpp',
    configuration: {
        'version': meson.project_version(),
        'port_services': port_services_path,
    },
)

executable(
    meson.project_name(),
    files('main.cpp', 'scan/scanner.cpp'),
    config,
    include_directories: include_directories('.'),
    dependencies: [
        dependency('asio', required: true),
        dependency('glaze', fallback: ['glaze', 'glaze_dep']),
    ],
    cpp_pch: 'pch/pch.hpp',
)