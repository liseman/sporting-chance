from pathlib import Path
body=Path("relay/phone.html").read_text().replace("PARSER",Path("relay/Parser.gs").read_text())
Path("SportingChance/Phone.h").write_text('static const char formHTML[] PROGMEM=R"WEB('+body+')WEB";\n')
