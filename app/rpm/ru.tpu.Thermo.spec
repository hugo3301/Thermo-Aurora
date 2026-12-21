Name: ru.tpu.Thermo
Version: 1.0.0
Release: 3
Summary: Temperature monitor for Arduino Uno and DS18B20
License: Proprietary
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(auroraapp)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(Qt5Sql)


%description
Display DS18B20 readings received over TCP and log them to SQLite and CSV.

%prep
%setup -q -n %{name}-%{version}

%build
%qmake5
%make_build

%install
%make_install

%files
%{_bindir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png


