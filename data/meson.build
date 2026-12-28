trawl_datadir = get_option('datadir') / meson.project_name()

if get_option('build_mode')
  install_data(
    'port-services.json',
    install_dir: trawl_datadir,
    install_tag: 'data',
  )
  port_services_path = get_option('prefix') / trawl_datadir / 'port-services.json'
else
  port_services_path = meson.current_source_dir() / 'port-services.json'
endif