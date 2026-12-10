set_project("im-select-win11mspy")
set_languages("cxx17")

target("im-select-win11mspy")
	set_kind("binary")
	add_files("main.cpp")
	add_cxxflags("/utf-8")
	add_links("comsuppw")
