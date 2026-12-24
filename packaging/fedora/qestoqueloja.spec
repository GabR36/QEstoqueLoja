%global commit 832a6448ee0974cb0af051059df355cb53edff29

Name:           qestoqueloja
Version:        2.13.0
Release:        1%{?dist}
Summary:        Sistema de controle de estoque, ERP e PDV para pequenas lojas
License:        GPL-3.0-or-later
URL:            https://github.com/GabR36/QEstoqueLoja
Source0:        https://github.com/GabR36/QEstoqueLoja/archive/%{commit}.tar.gz

BuildRequires:  cmake
BuildRequires:  gcc-c++
BuildRequires:  ninja-build
BuildRequires:  qt6-qtbase-devel
BuildRequires:  qt6-qtdeclarative-devel
BuildRequires:  qt6-qtcharts-devel
BuildRequires:  qt6-qttools-devel
BuildRequires:  qt6-qtsvg-devel
BuildRequires:  qt6-qt5compat-devel
BuildRequires:  zint-devel
BuildRequires:  quazip-qt6-devel
# QtRPT is not part of the Fedora base repositories; enable a repository
# providing its Qt 6 development package (the Debian equivalent is libqtrpt).
BuildRequires:  qtrpt-devel

%description
QEstoqueLoja é um ERP simples para controle de estoque e vendas em pequenas
lojas, com recursos de PDV, relatórios e emissão de NF-e/NFC-e.

%prep
%autosetup -n QEstoqueLoja-%{commit}

%build
%cmake -G Ninja -DCMAKE_BUILD_TYPE=Release
%cmake_build

%install
%cmake_install

%files
%license LICENSE
%{_bindir}/QEstoqueLoja
%{_datadir}/applications/qestoqueloja.desktop
%{_datadir}/icons/hicolor/256x256/apps/qestoqueloja.png
%{_datadir}/QEstoqueLoja/

%changelog
* Thu Dec 24 2026 QEstoqueLoja contributors - 2.13.0-1
- Add Fedora packaging
