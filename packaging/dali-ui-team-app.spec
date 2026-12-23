Name:       dali-ui-team-app
Summary:    DALi Team Application language sample
Version:    1.1.0
Release:    1
Group:      Applications/Graphics
License:    Apache-2.0
Source0:    %{name}-%{version}.tar.gz

%define app_ro_dir %TZ_SYS_RO_APP/%{name}
%define team_min_version 1.4.0
# DALi's pkg-config files report the API version even on older builds.
%define dali_min_version 3.0.5

BuildRequires: cmake >= 3.20
BuildRequires: gettext-tools
BuildRequires: pkgconfig(libtzplatform-config)
BuildRequires: pkgconfig(team-engine-dali) >= %{team_min_version}
BuildRequires: dali3-devel >= %{dali_min_version}
BuildRequires: dali3-adaptor-devel >= %{dali_min_version}
BuildRequires: dali3-ui-foundation-devel >= %{dali_min_version}

Requires: team-application >= %{team_min_version}
Requires: team-engine-dali >= %{team_min_version}
Requires: dali3 >= %{dali_min_version}
Requires: dali3-adaptor >= %{dali_min_version}
Requires: dali3-ui-foundation >= %{dali_min_version}

%description
The main member follows the system language. A Team View and a separate
Team UI window each have their own language menu.

%prep
%setup -q

%build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=%{app_ro_dir}
cmake --build build %{?jobs:-j%jobs}

%install
DESTDIR=%{buildroot} cmake --install build
install -Dm0644 packaging/%{name}.xml %{buildroot}%TZ_SYS_RO_PACKAGES/%{name}.xml

%files
%manifest packaging/%{name}.manifest
%license LICENSE
%{app_ro_dir}
%TZ_SYS_RO_PACKAGES/%{name}.xml
