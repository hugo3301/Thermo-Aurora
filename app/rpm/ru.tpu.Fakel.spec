Name: ru.tpu.Fakel
Version: 1.0.2
Release: 1
Summary: Temperature monitor for Arduino Uno and DS18B20
License: Proprietary
Source0: %{name}-%{version}.tar.bz2
BuildRequires: pkgconfig(auroraapp)
BuildRequires: pkgconfig(Qt5Quick)
BuildRequires: pkgconfig(Qt5Network)
BuildRequires: pkgconfig(Qt5Sql)
BuildRequires: pkgconfig(Qt5DBus)


%description
Display DS18B20 readings received over Bluetooth RFCOMM or TCP and log them to SQLite and CSV.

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
