import sys, cv2, numpy as np
def grade(raw, W, H, denoise=4):
    a = np.fromfile(raw, np.float32).reshape(H, W, 4); c = np.maximum(a[..., :3], 0); d = a[..., 3]
    # одиночные яркие точки
    med = np.dstack([cv2.medianBlur(c[..., i], 3) for i in range(3)])
    lum, ml = c.max(2), med.max(2); m = lum > ml * 2.2 + .25; c[m] = med[m]
    q = cv2.resize(np.maximum(c - .75, 0), (W // 4, H // 4), interpolation=cv2.INTER_AREA)
    g = sum(w * cv2.GaussianBlur(q, (0, 0), s) for w, s in ((.35, W / 700), (.22, W / 180), (.14, W / 55)))
    c = c + cv2.resize(g, (W, H), interpolation=cv2.INTER_CUBIC)
    c = np.clip(c * (2.51 * c + .03) / (c * (2.43 * c + .59) + .14), 0, 1) ** (1 / 2.2)
    im = (c[..., ::-1] * 255).astype(np.uint8)
    if denoise: im = cv2.fastNlMeansDenoisingColored(im, None, denoise, denoise * 1.8, 5, 15)
    y, x = np.mgrid[0:H, 0:W]; v = 1 - .28 * (((x / W - .5) * 1.7) ** 2 + ((y / H - .5) * 1.5) ** 2)
    f = im.astype(np.float32) * v[..., None].astype(np.float32); f += np.random.default_rng(1).normal(0, 1.6, (H, W, 1))
    return np.clip(f, 0, 255).astype(np.uint8), d
if __name__ == "__main__":
    im, _ = grade(sys.argv[1], int(sys.argv[2]), int(sys.argv[3])); cv2.imwrite(sys.argv[4], im)
