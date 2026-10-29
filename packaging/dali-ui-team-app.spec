Name:       dali-ui-team-app
Summary:    One-process DALi multi-language integration test
Version:    1.1.0
Release:    1
Group:      Applications/Graphics
License:    Apache-2.0
Source0:    %{name}-%{version}.tar.gz
BuildRequires: cmake >= 3.20
BuildRequires: gettext-tools
BuildRequires: pkgconfig
BuildRequires: pkgconfig(libtzplatform-config)
BuildRequires: pkgconfig(team-application) >= 1.3.15
BuildRequires: pkgconfig(capi-base-common)
BuildRequires: pkgconfig(dali3-core)
BuildRequires: pkgconfig(dali3-adaptor)
BuildRequires: pkgconfig(dali3-ui-foundation-integration)
Requires: team-application >= 1.3.15

%description
HOME and BUXBY Window members and an independent embedded Team View member.
Tests explicit text language, system defaults, translations and rendering.
Requires the multi-language development DALi SDK and a matching DALi 3 Team engine.

%define app_ro_dir %TZ_SYS_RO_APP/%{name}
%prep
%setup -q
%build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=%{app_ro_dir}
cmake --build build -- %{?jobs:-j%jobs}
%install
DESTDIR=%{buildroot} cmake --install build
mkdir -p %{buildroot}%TZ_SYS_RO_PACKAGES
install -m 0644 packaging/%{name}.xml %{buildroot}%TZ_SYS_RO_PACKAGES/%{name}.xml
%files
%manifest packaging/%{name}.manifest
%defattr(-,root,root,-)
%license LICENSE
%{app_ro_dir}/bin/*.so
%{app_ro_dir}/res/locale/*/LC_MESSAGES/*.mo
%TZ_SYS_RO_PACKAGES/%{name}.xml
