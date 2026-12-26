"""Junta motor (JS + WASM embutido), casa.js e a página num arquivo só."""
import pathlib, sys
src = pathlib.Path(__file__).parent / "src"
motor, saida = pathlib.Path(sys.argv[1]).read_text("utf-8"), pathlib.Path(sys.argv[2])
if "</script" in motor.lower():
    motor = motor.replace("</script", "<\\/script")
h = (src / "pagina.html").read_text("utf-8")
h = h.replace("/*MOTOR*/", motor, 1).replace("/*CASA*/", (src / "casa.js").read_text("utf-8"), 1)
saida.parent.mkdir(exist_ok=True)
saida.write_text(h, "utf-8")
print(f"{saida}: {len(h.encode()) // 1024} KB")
