SDL2_image 2.8.4 and SDL2_mixer 2.8.0 are downloaded here by `./gradlew fetchDependencies`
(runs automatically before the first build; needs internet once).
To do it by hand: extract the official release tarballs so that
deps/SDL2_image/CMakeLists.txt and deps/SDL2_mixer/CMakeLists.txt exist, then create an empty
file named .fetched inside each folder.
