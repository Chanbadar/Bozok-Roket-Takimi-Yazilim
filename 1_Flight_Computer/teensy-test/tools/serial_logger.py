import argparse
import datetime
import os
import sys
from typing import Optional

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    print("Hata: 'pyserial' kurulu degil. Kurmak icin: pip install pyserial", file=sys.stderr)
    sys.exit(1)


def port_bul(secilen_port: Optional[str]) -> str:
    if secilen_port:
        return secilen_port

    portlar = list(list_ports.comports())
    for p in portlar:
        desc = (p.description or "").lower()
        hwid = (p.hwid or "").lower()
        if "teensy" in desc or "16c0" in hwid:
            return p.device

    if portlar:
        return portlar[0].device

    print("Hata: Kullanilabilir seri port bulunamadi.", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    varsayilan_data_dir = os.path.join(
        os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        "src",
        "data",
    )
    parser = argparse.ArgumentParser(description="Teensy seri portunu ekrana ve CSV/LOG dosyasina kaydeder.")
    parser.add_argument("--port", default=None, help="Seri port (/dev/ttyACM0 veya COM3). Bos birakilirsa otomatik arar.")
    parser.add_argument("--baud", type=int, default=115200, help="Baud hizi (varsayilan: 115200)")
    parser.add_argument("--out-dir", default=varsayilan_data_dir, help="Kayit klasoru (varsayilan: teensy-test/src/data)")
    args = parser.parse_args()

    os.makedirs(args.out_dir, exist_ok=True)
    zaman_damgasi = datetime.datetime.now().strftime("%Y-%m-%d_%H-%M-%S")
    dosya_yolu = os.path.join(args.out_dir, f"telemetri_{zaman_damgasi}.csv")

    port_adi = port_bul(args.port)
    print(f"[LOGGER] Port: {port_adi} | Baud: {args.baud} | Kayit: {dosya_yolu}", flush=True)
    print("[LOGGER] Cikmak icin Ctrl+C basin.", flush=True)

    try:
        with serial.Serial(port_adi, args.baud, timeout=0.5) as ser, open(dosya_yolu, "a", encoding="utf-8", errors="replace") as f:
            while True:
                veri = ser.read(256)
                if veri:
                    metin = veri.decode("utf-8", errors="replace")
                    sys.stdout.write(metin)
                    sys.stdout.flush()
                    f.write(metin)
                    f.flush()
    except KeyboardInterrupt:
        print(f"\n[LOGGER] Kayit tamamlandi: {dosya_yolu}", flush=True)
    except serial.SerialException as e:
        print(f"\n[LOGGER HATA] Seri port hatasi: {e}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
