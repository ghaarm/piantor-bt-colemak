# ZMK lokal bauen

Die lokale Umgebung verwendet dieselbe ZMK-Version `v0.3` wie der GitHub-Build.
Alle heruntergeladenen Quellen und Werkzeuge liegen in `.zmk-workspace/` und
`.venv/`; die Firmware landet in `build-local/`. Diese Verzeichnisse werden von
Git ignoriert.

Beide Hälften bauen:

```sh
./scripts/build-zmk-local
```

Nur eine Hälfte bauen:

```sh
./scripts/build-zmk-local left
./scripts/build-zmk-local right
```

Die fertigen Dateien liegen direkt in `build-local/` und sind nach der jeweiligen
Hälfte benannt:

- `build-local/piantor_pro_bt_left.uf2`
- `build-local/piantor_pro_bt_right.uf2`

Das gilt auch, wenn nur eine Hälfte gebaut wird. Die technischen
Build-Zwischendateien bleiben außerhalb des Ausgabeordners in
`.zmk-workspace/local-build/`.

## Hinweis zum iCloud-Pfad und ZMK Studio

Zephyr 3.5 kann Devicetree- und Protobuf-Dateien nicht zuverlässig aus einem
Pfad mit Leerzeichen verarbeiten. Das Skript legt deshalb automatisch den
temporären Alias `/private/tmp/piantor-zmk-local` an. Quellen, Build-Verzeichnis
und Ergebnisse bleiben physisch in diesem Repository.

ZMK Studio wird im lokalen Build deaktiviert, weil dessen Protobuf-Generator
den Alias wieder zum iCloud-Pfad mit Leerzeichen auflöst. Bluetooth, USB-HID,
Keymap, Display, Mausbuttons und Scrollen werden normal gebaut. Der GitHub-Build
aus `build.yaml` bleibt davon unberührt und enthält weiterhin ZMK Studio.


## NixOS und Apple Silicon mit Nix

Der bestehende macOS-Build oben bleibt unverändert. Für Nix den Git-Checkout
in einen Pfad **ohne Leerzeichen** klonen, zum Beispiel `~/piantor-bt-colemak`.
Beim ersten Mal die Flake sperren (`nix flake lock`) und anschließend
`flake.lock` committen.

Die Entwicklungsumgebung (Nixpkgs-Pin, Python 3.11, Build-Werkzeuge) wird durch
`flake.nix` bereitgestellt. ZMK v0.3 und das ARM-Zephyr-SDK 0.16.8 werden beim
Setup projektlokal unter `.zmk-nix/<host>/` installiert. NixOS nutzt eine
FHS-Umgebung für die unveränderten SDK-Binaries, kein Docker und kein sudo.
Die Python-Pakete werden im eigenen venv installiert und die installierten
Versionen in `requirements-installed.txt` dokumentiert. Die transitiven
Python-Abhängigkeiten sind noch nicht vollständig gelockt.

```sh
nix develop --command zmk-env scripts/build-zmk-nix setup
nix develop --command zmk-env scripts/build-zmk-nix left
nix develop --command zmk-env scripts/build-zmk-nix all
```

Das Setup lädt die Toolchain und Git-Module nur beim ersten Build automatisch
bzw. bei explizitem `setup` erneut. Bei einem Fehler kann `setup` wiederholt
werden. Wie im bisherigen lokalen Build bleibt ZMK Studio deaktiviert; die
GitHub-Actions-Matrix und die Keymap werden nicht verändert. Die UF2-Dateien
stehen weiterhin in `build-local/`. Es wird nichts automatisch geflasht.
