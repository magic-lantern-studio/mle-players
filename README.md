# mle-players API pages

This branch holds the GitHub Pages site of the mle-players public API, the Rehearsal Player ActiveX control: the HTML reference, the Unix manual pages in `man/` and `players-man-pages.tar.gz`. Don't edit the generated files. To generate them again, with a checkout of the `master` branch:

```sh
doxygen/generate.sh /path/to/mle-players
```

The overview page is `doxygen/overview.md`. The descriptions of the methods are written there, from `AuStage.cpp`, as the interface definition has none. The pages were generated with Doxygen 1.9.8.
