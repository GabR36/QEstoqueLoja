{
  lib,
  stdenv,
  cmake,
  ninja,
  qt6,
  kdePackages,
  zint-qt,
  qtrpt,
}:

stdenv.mkDerivation {
  pname = "qestoqueloja";
  version = "2.13.0";
  src = lib.cleanSource ../.;

  nativeBuildInputs = [
    cmake
    ninja
    qt6.qttools
    qt6.wrapQtAppsHook
  ];

  buildInputs = [
    qt6.qtbase
    qt6.qtdeclarative
    qt6.qtcharts
    qt6.qt5compat
    qt6.qtsvg
    kdePackages.quazip
    zint-qt
    qtrpt
  ];

  cmakeFlags = [
    "-DCMAKE_BUILD_TYPE=Release"
    "-DCMAKE_INSTALL_PREFIX=${placeholder "out"}"
  ];

  meta = {
    description = "Sistema de controle de estoque, ERP e PDV para pequenas lojas";
    homepage = "https://github.com/GabR36/QEstoqueLoja";
    license = lib.licenses.gpl3Plus;
    platforms = lib.platforms.linux;
    mainProgram = "QEstoqueLoja";
  };
}
