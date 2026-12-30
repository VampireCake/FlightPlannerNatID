#!/bin/sh
# Pravi Release verziju i instalaciju: .pkg na macOS-u, .deb na Linuxu.
# Pokretanje:  sh setup/makeSetup.sh
set -e
PROJECT="$(cd "$(dirname "$0")/.." && pwd)"
UTILS="$HOME/natID.Utils"
case "$(uname -s)-$(uname -m)" in
	Darwin-arm64) COLLECTOR="$UTILS/macOS/arm64/SetupCollector" ;;
	Darwin-*)     COLLECTOR="$UTILS/macOS/x64/SetupCollector" ;;
	*)            COLLECTOR="$UTILS/linux/SetupCollector" ;;
esac
[ -f "$COLLECTOR" ] || { echo "Nedostaje: $COLLECTOR"; exit 1; }
chmod +x "$COLLECTOR"
if [ "$(uname -s)" = "Linux" ] && ! command -v patchelf >/dev/null; then
	echo "Nedostaje patchelf: sudo apt install patchelf"
	exit 1
fi

cmake -S "$PROJECT" -B "$PROJECT/build" -DCMAKE_BUILD_TYPE=Release
cmake --build "$PROJECT/build" --config Release

rm -rf "$PROJECT/setup-output"
mkdir -p "$PROJECT/setup-output"
# Objavljeni SetupCollector trazi promjenljive i pakete pored konfiguracije
SHARED="$HOME/natID.SDK/DevEnv/SetupCollectors"
cp -R "$SHARED/Packages" "$PROJECT/setup-output/"
sed "s|\$natIDSDKPath/bin|$HOME/natID.SDK/bin|" "$SHARED/EnvVariables.xml" > "$PROJECT/setup-output/EnvVariables.xml"
# SDK nema Regionals za svedski i latvijski, a u njega se nista ne dodaje: kopiraju se resursi i tu dopune
STAGE="$PROJECT/setup-output/home"
mkdir -p "$STAGE/natID.SDK/DevEnv"
cp -R "$HOME/natID.SDK/Common" "$STAGE/natID.SDK/"
cp -R "$SHARED" "$STAGE/natID.SDK/DevEnv/"
cp "$PROJECT"/setup/Regionals/*.xml "$STAGE/natID.SDK/Common/Regionals/"
CONFIG="$PROJECT/setup-output/FlightPlanner.xml"
sed "s|@PROJECT@|$PROJECT|g" "$PROJECT/setup/FlightPlanner.template.xml" > "$CONFIG"
HOME="$STAGE" "$COLLECTOR" "$CONFIG" "-exec=$PROJECT/build/Release"
rm -rf "$STAGE"
echo "Instalacija je u folderu: $PROJECT/setup-output"
