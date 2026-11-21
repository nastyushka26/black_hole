"""Эталонные изображения в постановке Luminet (1979) для верификации рендер-ядра (ТЗ 5.9.5, табл. 8 п. 3).

Метод: обратная трассировка нулевых геодезических Шварцшильда независимо от рендер-ядра.
Для каждого пикселя луч лежит в плоскости, проходящей через центр ЧД, наблюдателя и
направление на пиксель. В этой плоскости интегрируется уравнение орбиты фотона
    d²u/dφ² = 3Mu² − u,   u = 1/r,
методом RK4 по углу φ. Луч пересекает экваториальную плоскость (плоскость диска) при
φ = φ₀ + nπ, где tg φ₀ = −ctg θ₀ / sin α (α — позиционный угол пикселя, θ₀ — наклон).
n = 0 — прямое изображение, n = 1 — вторичное. Цвет — болометрический поток Пейджа — Торна
с учётом гравитационного и доплеровского смещения: F_obs = F_s / (1+z)⁴ (Luminet 1979, ур. 15–16).

Единицы: G = c = M = 1 (rs = 2). Луч, у которого u > 1/2, поглощён горизонтом.

Независимая проверка: точный интеграл φ(u) = ∫ du/√(1/b² − u²(1 − 2u)) (квадратура);
скрипт сравнивает его с RK4-трассировкой (self_check в luminet_reference.json).

Запуск:  python tools/luminet_reference.py [каталог_вывода]
Зависимости: numpy, scipy, matplotlib.
"""
import json
import sys
from pathlib import Path

import numpy as np
from scipy.optimize import brentq
from scipy.integrate import quad

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

M = 1.0
RS = 2.0
R_IN = 6.0           # rISCO = 3 rs
R_OUT = 40.0         # rout = 20 rs
B_CR = 3 * np.sqrt(3)


# ---------------------------------------------------------------- геометрия
def phi0(alpha, incl):
    """Угол в плоскости луча до первого пересечения плоскости диска, (0, π)."""
    return np.mod(np.arctan2(-np.cos(incl), np.sin(alpha) * np.sin(incl)), np.pi)


# ---------------------------------------------------------------- трассировка
def trace(b, alpha, incl, D=1e6, n_steps=3000, n_images=2):
    """Возвращает радиусы пересечения диска r_n (nan, если луча нет) для n = 0..n_images-1.

    b — прицельный параметр, alpha — позиционный угол (массивы одной формы).
    D — расстояние наблюдателя (1e6 ≈ бесконечность).
    """
    b = np.asarray(b, float)
    alpha = np.asarray(alpha, float)
    targets = [phi0(alpha, incl) + k * np.pi for k in range(n_images)]
    phi_max = targets[-1].max() + 0.01
    h = phi_max / n_steps

    u0 = 1.0 / D
    du0 = np.sqrt(np.maximum(1.0 / b**2 - u0**2 * (1 - 2 * M * u0), 0.0))
    y = np.stack([np.full_like(b, u0), du0])
    alive = np.ones_like(b, bool)
    out = [np.full_like(b, np.nan) for _ in targets]

    def f(s):
        return np.stack([s[1], 3 * M * s[0] ** 2 - s[0]])

    phi = 0.0
    for _ in range(n_steps):
        k1 = f(y)
        k2 = f(y + 0.5 * h * k1)
        k3 = f(y + 0.5 * h * k2)
        k4 = f(y + h * k3)
        y_new = y + h / 6 * (k1 + 2 * k2 + 2 * k3 + k4)
        phi_new = phi + h
        for t, o in zip(targets, out):
            hit = alive & (phi < t) & (phi_new >= t) & np.isnan(o)
            if hit.any():
                w = (t[hit] - phi) / h
                u_hit = y[0][hit] * (1 - w) + y_new[0][hit] * w
                o[hit] = np.where(u_hit > 0, 1.0 / np.maximum(u_hit, 1e-12), np.nan)
        alive &= (y_new[0] > 0) & (y_new[0] < 1 / (2 * M))
        y, phi = y_new, phi_new
    return out


# ---------------------------------------------------------------- независимая проверка квадратурой
def _G(u, b):
    return 1.0 / b**2 - u**2 * (1 - 2 * M * u)


def r_at_angle(b, gamma):
    """Радиус фотона (пришедшего из бесконечности с прицельным параметром b)
    после поворота на угол gamma. Точный интеграл φ(u) = ∫ du / √(1/b² − u²(1 − 2Mu)).
    nan — луч к этому углу уже поглощён или ушёл на бесконечность."""
    if b > B_CR:
        u_p = brentq(lambda u: u**2 * (1 - 2 * M * u) - 1 / b**2, 0.0, 1 / (3 * M))

        def phi(u):  # замена u = u_p(1 − s²) убирает особенность в периастре
            s0 = np.sqrt(max(1 - u / u_p, 0.0))
            val, _ = quad(lambda s: 2 * u_p * s / np.sqrt(max(_G(u_p * (1 - s * s), b), 1e-300)),
                          s0, 1.0, limit=200, epsabs=1e-12, epsrel=1e-11)
            return val

        phi_p = phi(u_p)
        if gamma <= phi_p:
            target = gamma
        elif gamma < 2 * phi_p:
            target = 2 * phi_p - gamma
        else:
            return np.nan
        u = brentq(lambda x: phi(x) - target, 0.0, u_p, xtol=1e-14)
    else:
        def phi(u):
            val, _ = quad(lambda x: 1 / np.sqrt(_G(x, b)), 0.0, u, limit=200, epsabs=1e-12, epsrel=1e-11)
            return val

        if gamma > phi(0.5 / M):
            return np.nan
        u = brentq(lambda x: phi(x) - gamma, 0.0, 0.5 / M, xtol=1e-14)
    return 1.0 / u if u > 0 else np.inf


def isoradial(r, incl, n=0, n_alpha=73):
    """Изорадиаль b(α): прицельный параметр пикселя, в котором видна точка диска радиуса r
    (n = 0 — прямое, n = 1 — вторичное изображение). Берётся внешний корень."""
    alphas = np.linspace(0, 2 * np.pi, n_alpha)
    bs = np.full(n_alpha, np.nan)
    grid = np.geomspace(B_CR * 1.0001, 80, 70) if n else np.geomspace(1.0, 80, 70)
    for i, a in enumerate(alphas):
        g = float(phi0(a, incl)) + n * np.pi
        f = np.array([r_at_angle(b, g) - r for b in grid])
        idx = [j for j in range(len(grid) - 1)
               if np.isfinite(f[j]) and np.isfinite(f[j + 1]) and np.sign(f[j]) != np.sign(f[j + 1])]
        if idx:
            j = idx[-1]
            bs[i] = brentq(lambda b: r_at_angle(b, g) - r, grid[j], grid[j + 1], xtol=1e-10)
    return alphas, bs


# ---------------------------------------------------------------- физика диска
def flux_ss(r):
    """Поток Пейджа — Торна (Luminet ур. 15), безразмерный, r в единицах M."""
    x = np.sqrt(r)
    s3, s6 = np.sqrt(3), np.sqrt(6)
    with np.errstate(invalid="ignore", divide="ignore"):
        log = np.log((x + s3) * (s6 - s3) / ((x - s3) * (s6 + s3)))
        f = 1.0 / ((r - 3) * r**2.5) * (x - s6 + s3 / 3 * log)
    return np.where(r >= R_IN, f, 0.0)


def one_plus_z(r, b, alpha, incl):
    """1 + z для вещества на круговой кеплеровой орбите (Luminet ур. 19)."""
    return (1 + np.sqrt(M / r**3) * b * np.sin(incl) * np.cos(alpha)) / np.sqrt(1 - 3 * M / r)


# ---------------------------------------------------------------- рендер
def render(incl_deg, half_width, N=700, D=1e6, angular=False):
    """Изображение диска. angular=False: оси — прицельный параметр (M), наблюдатель на бесконечности.
    angular=True: оси — углы на небе неподвижной камеры на расстоянии D (градусы)."""
    incl = np.radians(incl_deg)
    xs = np.linspace(-half_width, half_width, N)
    X, Y = np.meshgrid(xs, xs[::-1])
    alpha = np.arctan2(Y, X)
    if angular:
        psi = np.radians(np.hypot(X, Y))           # угол между лучом и направлением на ЧД
        b = D * np.sin(psi) / np.sqrt(1 - 2 * M / D) + 1e-9
    else:
        b = np.hypot(X, Y) + 1e-9
    r_dir, r_sec = trace(b.ravel(), alpha.ravel(), incl, D=D)
    r_dir, r_sec = r_dir.reshape(b.shape), r_sec.reshape(b.shape)
    img = np.zeros_like(b)
    for r_n in (r_sec, r_dir):  # прямое изображение перекрывает вторичное
        ok = np.isfinite(r_n) & (r_n >= R_IN) & (r_n <= R_OUT)
        val = flux_ss(r_n[ok]) / one_plus_z(r_n[ok], b[ok], alpha[ok], incl) ** 4
        img[ok] = val
    if angular:
        # тень: лучи, поглощённые горизонтом, — b < b_cr
        shadow = b < B_CR
    else:
        shadow = b < B_CR
    return xs, b, img, r_dir, r_sec, shadow


def vertical_cut(xs, r_n):
    """Границы изображения диска на вертикали через центр (x = 0): (низ, верх) для y>0 и y<0."""
    col = r_n[:, len(xs) // 2]
    ys = xs[::-1]
    disk = np.isfinite(col) & (col >= R_IN) & (col <= R_OUT)
    up, lo = ys[disk & (ys > 0)], ys[disk & (ys < 0)]
    res = {}
    if up.size:
        res["above"] = [round(float(up.min()), 2), round(float(up.max()), 2)]
    if lo.size:
        res["below"] = [round(float(-lo.max()), 2), round(float(-lo.min()), 2)]
    return res


def plot_case(out, label, xs, img, r_dir, r_sec, title, unit, circle_r):
    ext = [xs[0], xs[-1], xs[0], xs[-1]]
    vmax = np.percentile(img[img > 0], 99.5)
    fig, axes = plt.subplots(1, 2, figsize=(14, 7.2), dpi=130)
    ax = axes[0]
    ax.imshow(np.clip(img / vmax, 0, 1) ** 0.5, extent=ext, cmap="gray", origin="upper")
    ax.add_patch(plt.Circle((0, 0), circle_r, fill=False, ls=":", color="tab:red", lw=0.8))
    ax.set_title("Observed bolometric flux F_s/(1+z)^4 (Luminet 1979 style)", fontsize=9)
    ax = axes[1]
    ax.set_facecolor("white")
    colors = {6: "tab:red", 10: "tab:orange", 20: "tab:green", 30: "tab:blue", 40: "tab:purple"}
    for r_n, ls in ((r_dir, "solid"), (r_sec, "dashed")):
        rr = np.where(np.isfinite(r_n), r_n, np.nan)
        ax.contour(xs, xs[::-1], rr, levels=list(colors), colors=list(colors.values()),
                   linestyles=ls, linewidths=0.9)
    ax.add_patch(plt.Circle((0, 0), circle_r, color="black"))
    handles = [plt.Line2D([], [], color=c, label=f"r = {r}M = {r / 2:g} rs") for r, c in colors.items()]
    handles += [plt.Line2D([], [], color="k", ls="solid", label="direct image (n=0)"),
                plt.Line2D([], [], color="k", ls="dashed", label="secondary image (n=1)")]
    ax.legend(handles=handles, fontsize=7, loc="upper right")
    ax.set_title("Isoradials", fontsize=9)
    for ax in axes:
        ax.set_xlim(xs[0], xs[-1])
        ax.set_ylim(xs[0], xs[-1])
        ax.set_aspect("equal")
        ax.set_xlabel(f"x, {unit}")
        ax.set_ylabel(f"y, {unit}")
        ax.grid(alpha=0.25)
    fig.suptitle(title, fontsize=10)
    fig.tight_layout()
    fig.savefig(out / f"{label}.png")
    plt.close(fig)


def main(out_dir):
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    report = {"units": "G=c=M=1, rs=2M", "b_cr_M": round(B_CR, 4), "r_in_M": R_IN, "r_out_M": R_OUT, "cases": {}}

    # 1) самопроверка RK4-трассировщика по точной квадратуре
    rng = np.random.default_rng(1)
    incl = np.radians(80)
    errs = []
    for _ in range(40):
        b = float(rng.uniform(B_CR + 0.3, 40))
        a = float(rng.uniform(0, 2 * np.pi))
        for n in (0, 1):
            r_q = r_at_angle(b, float(phi0(a, incl)) + n * np.pi)
            r_t = trace(np.array([b]), np.array([a]), incl)[n][0]
            if np.isfinite(r_q) and np.isfinite(r_t) and r_q <= 2 * R_OUT:
                errs.append(abs(r_t - r_q) / r_q)
    report["self_check"] = {"points": len(errs), "max_rel_error_r": float(max(errs))}
    print(f"self-check: {len(errs)} points, max |r_RK4 - r_exact| / r = {max(errs):.2e}")

    # 2) наблюдатель на бесконечности: условия Luminet (80°) и ТЗ (85°)
    for incl_deg, label in ((80, "luminet_incl80"), (85, "tz_incl85")):
        xs, b, img, r_dir, r_sec, _ = render(incl_deg, half_width=45.0)
        plot_case(out, label, xs, img, r_dir, r_sec,
                  f"Schwarzschild, thin disk 6M–40M (3–20 rs), inclination {incl_deg}°, observer at infinity. "
                  f"Axes: impact parameter in M = GM/c². Red: b_cr = 3√3 M",
                  "M", B_CR)
        case = {"vertical_cut_direct_M": vertical_cut(xs, r_dir),
                "vertical_cut_secondary_M": vertical_cut(xs, r_sec)}
        incl = np.radians(incl_deg)
        iso = {}
        for name, r in (("r_in_6M", R_IN), ("r_out_40M", R_OUT)):
            for n in (0, 1):
                a, bs = isoradial(r, incl, n=n, n_alpha=25)
                iso[f"{name}_{'direct' if n == 0 else 'secondary'}"] = {
                    f"{np.degrees(x):.0f}": (None if not np.isfinite(v) else round(float(v), 2)) for x, v in zip(a, bs)}
        case["isoradials_b_M_by_position_angle_deg"] = iso
        report["cases"][label] = case
        print(label, case["vertical_cut_direct_M"])

    # 3) сцена приложения: неподвижная камера на r0 = 100 rs = 200M, наклон 85°, оси в градусах
    D = 200.0
    xs, b, img, r_dir, r_sec, _ = render(85, half_width=16.0, D=D, angular=True)
    psi_sh = float(np.degrees(np.arcsin(B_CR / D * np.sqrt(1 - 2 * M / D))))
    plot_case(out, "scene_r0_100rs_incl85", xs, img, r_dir, r_sec,
              "Application start view: static camera at r0 = 100 rs, inclination 85°. Axes: angle on the camera sky, degrees. "
              f"Red: shadow edge {psi_sh:.3f}°", "deg", psi_sh)
    report["cases"]["scene_r0_100rs_incl85"] = {
        "shadow_angular_radius_deg": round(psi_sh, 4),
        "vertical_cut_direct_deg": vertical_cut(xs, r_dir),
        "vertical_cut_secondary_deg": vertical_cut(xs, r_sec),
    }
    print("scene", report["cases"]["scene_r0_100rs_incl85"])

    (out / "luminet_reference.json").write_text(json.dumps(report, ensure_ascii=False, indent=1), "utf-8")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "docs/reference")
