## Subresource Integrity

If you are loading Highlight.js via CDN you may wish to use [Subresource Integrity](https://developer.mozilla.org/en-US/docs/Web/Security/Subresource_Integrity) to guarantee that you are using a legimitate build of the library.

To do this you simply need to add the `integrity` attribute for each JavaScript file you download via CDN. These digests are used by the browser to confirm the files downloaded have not been modified.

```html
<script
  src="//cdnjs.cloudflare.com/ajax/libs/highlight.js/11.13.0/highlight.min.js"
  integrity="sha384-HPDiZH3VH3/PC7ILEZLYVpupapTovxY3IbXZXm0exUn0ZzPiwkY98PIkNEJ84S38"></script>
<!-- including any other grammars you might need to load -->
<script
  src="//cdnjs.cloudflare.com/ajax/libs/highlight.js/11.13.0/languages/go.min.js"
  integrity="sha384-irMI6vxZ9Jnehy1YUhk6t4cyDOjhR9ldTf3CrHlFG4du3Ej5aHi6O7znYf11Y3EW"></script>
```

The full list of digests for every file can be found below.

### Digests

```
sha384-ER8HgiSJoTGH+9XH0RtscJ3OO1eD/pvbhsmfItPjlgHCoWQASFhK8/FP1NveQVPY /es/languages/bash.js
sha384-w9dvFZonvmbhwkoF901m6k2FVY0p9BKugqBzKZHOQD37951jRrXGTiiclYenOnF9 /es/languages/bash.min.js
sha384-DROw5mainqWPXmtpVBqphDX65zu0pczzLczORSFGiU4fFXWVjwr1QEeMAvb6kBqL /es/languages/c.js
sha384-u8yK+woaqVONuEk0Aj3dNE8rt7e56+ry7KE0pt53wErPNUMX8h+/d91vLV4ljjTB /es/languages/c.min.js
sha384-ZjdCvMq9gUSnWMjIm2fOt7HXXtr0CFRhERE8kO+I6TiDvUORN329Rf/GtxXrbR7+ /es/languages/cmake.js
sha384-ciBBFzNdtUC4Z/6GNh/qObxNQTOX/yU6UFFle5FZ9W+d87wQPtv+7iHxD0h0dB+U /es/languages/cmake.min.js
sha384-ucygfT7SwQLhGb7VAZ600UyYzvpW0YMG682UddtKMV0c4CasVqAFf722+JL1QSb6 /es/languages/cpp.js
sha384-vUlw/ncVkRVh5WhHLZ5pcrKP2d2wqlY1dH1qT9zuTgj5KFiVVkTig7XddN+EeBI3 /es/languages/cpp.min.js
sha384-aockoHQqQRij7WZ7i7K2Sl/A9YtBP0MQgbKoAOM3G55MadODBfsVB2T3hRpWenTe /es/languages/css.js
sha384-Ivq3RzhvR8XUCMX4vJHOHYCrH9hZLcZg8xy9XQsWKtLNOw6QNtrRPdW+6MlnUwQJ /es/languages/css.min.js
sha384-JCTLc3Hh6xB+PYXXBo+p2jwebP7Ch74TUIE+gh+SjRHPBN93sxC2ZrZ39eJooWql /es/languages/diff.js
sha384-Ld5awyMM6rkfB2JNMwue2kLthKTst3xG+f+7lbZSjbqZLUAB2+tfFVKGMNLUMoQu /es/languages/diff.min.js
sha384-SLK8psCNIbONh5iaSMvODu0vhBHQCtbqGPJdECCIU25mBkOcYTVI7tf6D1kyEngD /es/languages/dos.js
sha384-v1/SNAtBs3SdSDXUXaEi3Dh/M7fuBklW8Q/tmOS9DX7pUzApFLGlAlAA0ryR7v9G /es/languages/dos.min.js
sha384-5ClMeUuzd1OrSF8nHFZBblLBGuFC4JR7pe3nl8oiuj+ofBv8tV9NuuGlgCyghJjl /es/languages/glsl.js
sha384-9hVYzwE8lMlalJLTjam0BNlwL+IpI8K/PPWtXSwyzYJ7c3ppPllXxQfPOdP3RFts /es/languages/glsl.min.js
sha384-X8z6sTbHeczUwc9SKfd30Eg5/5oqjtzFUtm36luYTWD2XhWgV4Tggy4MEXxAb3P0 /es/languages/http.js
sha384-augWIikwW9ecRHMLG0bMeGwxHeZvKJxKyIlxIMXaratNS2mWZRNqTFkxOPIYJJk/ /es/languages/http.min.js
sha384-HzzMnsaQ987zIydmGgzZch1qIl9PjY8KNLN80ED6DVoRmvE82xqaVEc/SgRd2VxM /es/languages/ini.js
sha384-VYQNr/F/63N1Iz6txYVwkJVTSKVB3Ip6VMaKQzya2CtFLxTAM7Zrq43r6G5PAJOT /es/languages/ini.min.js
sha384-qAhk3AnSQKIjyQgHyaAho4I+XSB/gk0uHzy/4KMHuZBXuMGmnoCN4IxFRFwvYAXi /es/languages/javascript.js
sha384-r/qvxEqPBE2nqCkAAanqdTiQ5emO0K1WFKTmYxJnisVedR0UKL2vzE1m6I8sCjV+ /es/languages/javascript.min.js
sha384-XaR6MyX36wH0UJ6hvy5CX+QYzIDsP1AGFh1L14z0Y7+PMGISUtmUKWsecn9cRIt8 /es/languages/json.js
sha384-us2zfJx3o5hleAtTkpx8ilkxqycrLWXQs9mOCGxMPo3HibIbpbRzAd9SWn0amv4M /es/languages/json.min.js
sha384-1pe+oIz037kv4xXNaJzAa6PoHu/yywZfCGY4/zi0wxE0vpNvfePNrMqzE73yJhXQ /es/languages/latex.js
sha384-zXXhFn/ocC8KRLNoKld0k3xwq+V3OoQfrpQ87AL4KeEpAdrUZOTYJogzAcREiQAT /es/languages/latex.min.js
sha384-quzuSbjL8F8YQf43sSFyp73kzi/ZKRUnB9DYB4wOrNsW6Wii+RGodFx7xUbQGs8s /es/languages/less.js
sha384-duVhv++nJhCZnMgJ5IUEUxTrP69BcXJo7y2gGDGBJQJgElIuYHCiA5jpq7LdSniy /es/languages/less.min.js
sha384-NXnn3d4ZwUSeTMdM2vu40Da4NFB4bhKpwALWwwskecu/wzHg2pG0v78DslHpgdDC /es/languages/makefile.js
sha384-/nTuiv0F+WXmmHw87n+0oWnhN9OF+peb6srhJZtt74wP7IaA9ogFIF/QGg+3BBsS /es/languages/makefile.min.js
sha384-hgMj0swdssnibIqLB/21+DowchrNOjFbv+EDhZFHaEZzQc7Elw0quKWYyfwD9PiH /es/languages/markdown.js
sha384-RyGgNKp0+nt1UnDgMxRVYXOGHw4qQR6diwpCa4wzI1+F06PdRWXDES0biA9Im96d /es/languages/markdown.min.js
sha384-5IhA2GuY1MU87mQ7PUdrgtvD6EZfHUJTBLHqb8C3knce2MC77kEvbfxEv9imR2d7 /es/languages/mathematica.js
sha384-5IchW1wESUoUhvMUE0YryDgMuMSrgdDO/iOsj0CYjhQKP1VvNvNrwxUHdSw59DMV /es/languages/mathematica.min.js
sha384-DlvziOwGIRTydemCezLUQGD6bpD8gba3296gNTlxauIaQusm6gHn0RJT61WyriZk /es/languages/nsis.js
sha384-C+PxJb4vRs0iUV7SYr41Bc7KuuBKiR5RaSNrOPsUd+KP0l1CEScac4fFqAqBaG7q /es/languages/nsis.min.js
sha384-sGnoEbhPFbrbSIjonoj1uDXSjrhhZeJgXl739KUTMcDXNmYdAcrgcxddY9J+5qUw /es/languages/objectivec.js
sha384-cOOEQLbIBWAm0S86LcVkmCcA3/mUv7As/PNgFwclUkurHqVQ0yxNLucFikFMad5Z /es/languages/objectivec.min.js
sha384-r1cQyPqxGhEoiw0W/zAdPyGxmItQNIHYecAjyx8bWFmLIP40a6kedMJ+6+rBJA+4 /es/languages/plaintext.js
sha384-uKkgN6ON28kpUF7Ts37ox15oIiUX0Gz6pZcjgM0EL4G2Hsnag4nM0GpVRMzJfYN2 /es/languages/plaintext.min.js
sha384-koLjOl3hbUqAZLcQu29DZ1Ql3O/oTn3vLmdj8pYPdHU3rgVk0Juyo6rXj4TFAJwg /es/languages/powershell.js
sha384-Aw/1qTGOQ8aJYQFkh8GXojx1yfPhAoxMJNZK1309K4kAUeYtPX3xwXbRPOkgiN12 /es/languages/powershell.min.js
sha384-RRfbEjlIqFbUn8uPua9o2rwJ5L/sgOHK3XYlR+LPtSEKAekeAB8AnDM14/ZaIGSY /es/languages/python.js
sha384-7gEH3bSOtiTIYhEOzenuv+srgGfq4ma1C2ZsZCmh+GCuLRIWWKmGOsgHv4UUOfMh /es/languages/python.min.js
sha384-3Rf5BwWUtF7sbXtPbhckhg4AI1sJR9wIQZRX1gNNDeJd9e4Vs9BVV2Kb8spfDnNI /es/languages/ruby.js
sha384-5OeejuQU+xigoDdeaqVgJL6gvXnEDIqlbMxow4QIizGj8cwofuG1ZDne2/LdLsK3 /es/languages/ruby.min.js
sha384-ac0NERBI9WHH0nB9XqiNJ1vjOC6q9yCqLVIr7mK62mZu4vECHXagoAKZDzv9A3Kj /es/languages/shell.js
sha384-CmPLqe3WGBinWAl/8Bx3CJzgKLbCMjqgS4miDZTfOrEvJ0lFgV/yzPRZNf98QMK6 /es/languages/shell.min.js
sha384-JrFXTY4xNJ+3sIEbHWdb6BzD7qMFnHZzR688/v3RI+DgO1R6/qiWlrBFfKGCtkwR /es/languages/smali.js
sha384-4Wko5FFMlQoffRaunHzApUmQbm6sBYq3SvzcieqIt+kamwBcXHaymyqLRc3td3t4 /es/languages/smali.min.js
sha384-naVvROnu/Xh0a2U+Zbo1PCUpVcvb2mIYj+12LBCq30BPfM5sd3KIIMto0F90zLTY /es/languages/xml.js
sha384-/6FAczVD2jjWxOecQfrwd6aRqgUC6xSpi+YyBbrxiquSInhnJ2/GI+LYOx1gysd9 /es/languages/xml.min.js
sha384-Y6HfAfby3E/gZ7RT5yQA80KnR42UcSUBxBq2mXm4myyxkc3ArX7Emu5xboQiBHDs /es/languages/yaml.js
sha384-6BVzIlZS7lKlZZ7DIR25IXhC5XJZ7xAGLy5VOZqQ7zOitESJk1ggYe676OJOCyBf /es/languages/yaml.min.js
sha384-Wf3m+I5PA/Alb9yLYzowwC+f9kXG0b6+O7UWUbdcQwV5Xcsm8OX/ux9NiJLMc8/W /languages/bash.js
sha384-qvQAtAlbvrbFbHbWpggYLpAhvch0huDwDnlJqu1WUnBcBQC36V24ddmOOI07nx9R /languages/bash.min.js
sha384-F3+uGDgHvVw9BvszGGJM/4nnzAMekfgWZlW37zhCHz0Hz0m9NMueI5D77/jXYBT5 /languages/c.js
sha384-QF45z5+uEWm2RPbJ8NY14lpQ6xpyo05FqL3hCRi5vJgkuCKI4kV0uxp57ipYa2tD /languages/c.min.js
sha384-UY0ldHC46CXhUUQsm8b+2bYgQegLARXSVrZ+oZZgRdxA78reO51q0obmExoAsrQh /languages/cmake.js
sha384-Jf200FSLDdI+Dgw9O3NBMXnjTxFzLHLP8SmW8geVFx1LiczJ8qaUsK8wM/4tqter /languages/cmake.min.js
sha384-t3y/r5T2ynoxlbqoW08EJ6VyH1r9YBojFoV0Ms+GoDUIm3v2OPAWQONHYMzbxQ2K /languages/cpp.js
sha384-nS5f6M1VxJaD0EetNOx3yRPTbKP4KE5yXpwDhIw4yhuYmQ3sMRjnc4NJU7IG1Ooz /languages/cpp.min.js
sha384-sbiPCE8z7tdhYUIRCfibrJm8dwYhw2AQy0ZIIM37IpQDE3riifOuZgJqyaxzP3eI /languages/css.js
sha384-KzVoMnBQ9/zd/fGPAUThD3uRIU69LiqkLEuln5IUegBxOGX6a2jjdpOZQTPf+2vz /languages/css.min.js
sha384-KWwX2ZQpby9T7G1coaJTNzyp1kE1zg06UIGXVKxBJNt0qz0cPALTAnOvxQcL4SPO /languages/diff.js
sha384-tK6yssqDvwSM6Muqx3WVwOVTIuJjuT+A/Th+4s7DmSLwD9Cdyp3jklnB7krHtoij /languages/diff.min.js
sha384-r/xMbjFuuT4Dg0JyQegJBwCFyhuXE66fPCx65UM41NkFLSScEu5sj9V41GFC+Rpn /languages/dos.js
sha384-A2OdAykwo2QBIQ/h3ARGXGSKwaKBxJaRaUPlulGESsgHUOVTOXviM3QiDcpsizJ3 /languages/dos.min.js
sha384-efT8Tu51Y/8/CBFj7/2ok2yemJAeSSz0KWkUbwG/0p76Oerk4CuJdGNxui7rPbbT /languages/glsl.js
sha384-81IsrZGSQrN6NS5mBut4UM4CeGD1hfHo4K8BnVzk32KRZITn4J1iJRLhDM/zjTAs /languages/glsl.min.js
sha384-9fo989yiOggZiHMJisHi3huK4KURsIXnhFHqw99I6qKC+aQUEWW/KVEVx8xVJCAA /languages/http.js
sha384-YTBD7nBPx3DO8YALglh99bNaKJs+APb4zD6yxOfh5FgGRESQhPPwJGzfJVBxV3FN /languages/http.min.js
sha384-0hAk3c9LOWUpZvU8dZxxAqvPXM5suNs6XYbD8fffILjSBmHPYvKk/JW766aUq8JZ /languages/ini.js
sha384-aDyJYS2ywfDJVhFMKSmceycZegqg5DvBjT3VK8vIa0GisKoKqcRpkp/rnWPB9fz+ /languages/ini.min.js
sha384-oJv/SIk/uwZuEoycM9fO7iOXn3RPEYxKAh3AQ98GQIIy9YjSLjjc+nfIa+NYs+37 /languages/javascript.js
sha384-nwMnfkqAsll30ZS8Gy3p3Fu1zNgvWfB76QlLz38dXLLAVkS0hw3dF8dtRgdRNBTo /languages/javascript.min.js
sha384-uJIXVGL7nRHcLVOHjongHUl3dUtMUF7ns9ffFVPHs2GYx2jgX+KkoEufE8SI6Ri4 /languages/json.js
sha384-byTGN1e9uAh/G5tS+GQFLAZO29faDl45LJ8wi4VTM5+2Bd/kiVioFKoE+K9dW5bY /languages/json.min.js
sha384-JY/RmmqAVh6axeTc+Xt05WtBPFKSJWUkm7EPYOl39Wk0OBPBd/ql9ocUjemltj6+ /languages/latex.js
sha384-woX+GAT1BEeZcAcUiulKEE8G607ex5mANPgD0wWIYAwqTYEaySjB0BJeMNqdz6bB /languages/latex.min.js
sha384-ItHa8M4CN/6KbL7tGx+TOCrdXi/5gxWFPuwCtvZ5G5OY0TcZ43ePpv9UzMu9wVjQ /languages/less.js
sha384-n9+SjQfDc/Re9gOQAXFZvsbumldjMpPVgxCSCPR0t4uf3ifqtjHTXo7FYvSS2fDl /languages/less.min.js
sha384-3/K3QZi7hgRwz6W1o5dDrMJ4n+YEMXWC47MpiDigiAkGK5gUsRazxV3x8KbveArN /languages/makefile.js
sha384-gWjkhoReq2V/dXWwRNHRRwW3tZX1t6FUj4S1LrDUEAS8CAVFkX44TsSRNn/J5ZGd /languages/makefile.min.js
sha384-W2TafuKC8o0lIG/q/UtlQcj73TYizRbFALDYD+j0MUsvoACCht1u6vj2GeElOYsI /languages/markdown.js
sha384-7QCQI7k32axXmoG/qQ17HxHMBJiRhI6sgsvI6WngjHwME1YTIh89WUJFtBymUtF8 /languages/markdown.min.js
sha384-CeIyxDBzJDM58G0s68KMnwbq8PFC9ar4VRlWioXHMWfTZeQNKvYFmGvN3Cwetucw /languages/mathematica.js
sha384-NblvKIfte9HLIdUW2VOHNFxJdxMY+slrfl1lb3TSiG/wC9o4Dp3jOQ+92dzL+RCW /languages/mathematica.min.js
sha384-AwBgR6FeZKoUGnNykOjMXA/FJ/c/jBWVg0LcCInMk9QxflmRuRQQrJ9x70Y/3uzj /languages/nsis.js
sha384-/l4t/+mtF6XLEt7PUjEKHfY5sCwSe1+hoddT5QpAljYYDBnWv/A6CAsnq8AsazQe /languages/nsis.min.js
sha384-MwEJbfEXMgJ/RpuoHds09tjWZq1IrkIOA6g45DaPdMK3nCTAHEd+LtFsmFrhRNVu /languages/objectivec.js
sha384-O1ghtPd3imqO1eTKvOzo5ZMhtoUTuBoeNCBQicMy5SX0+G0Gkpqmasg5B7w2UxxS /languages/objectivec.min.js
sha384-wlLZwTYeJjACnIF0rpdaLeuu0JnPBlwKgAd7vjuxQt+hfTZGmBKAF8fBdJl+UESg /languages/plaintext.js
sha384-KWXoyaow9pUBR3wmaqW0lp0v7lstTqY8F0A+LRIUftlF3ZN9s585CiEH4uPkJMWE /languages/plaintext.min.js
sha384-s9kGet2d54QR1kpi6nBWV6O5jcPaH+L8u1knPcBKGdYn4JQr7SVTTAP76YgRnxdi /languages/powershell.js
sha384-F/ENlKy+bQTbobSBogg5c5TJX/zMTjl4RaQD8ESwu2Hx4tBlmUJnwyj18Skk3sTF /languages/powershell.min.js
sha384-gqHMIbOyU+OHUK97vym7NTsVZu89IZ/yIIYPn0xU+ssomVIu7aIh+XWTY98lcspE /languages/python.js
sha384-USFuMzADnUBxYLNXa09c0M5Sn44IvOpCDUNN39ig1aXZPRt3agPKi+Xeq7qNquPt /languages/python.min.js
sha384-kUarMq98ayzpINCiJT/1tfT4eVVBR2simdF4NPrJaJUYCFCqMyOC4ALLmVqOgkqi /languages/ruby.js
sha384-S5hzVwCpwyRUnFG0GamXHy1+l3YuuZwBX/K+yTdeuvATzKJA++qelCXzhDnkOH3h /languages/ruby.min.js
sha384-wVnwy3LKkeT6T5qux/n4oyptYIsF/wNbQ+ERTgMfQJHDdKrCBMe/ZfctrJ2F+8iC /languages/shell.js
sha384-Y7fbBhSZ4Lp+E2/SV6vPIEAOBdbENEzh4KPFwgERqOtTMurxKxbS3OrNC6BGOyDJ /languages/shell.min.js
sha384-Yhso3THX7nkuK+9cLB/4L07bQhZ7Zpn1PQ2yfoQbCZgwzZguA4kq0+14wM3zCG0a /languages/smali.js
sha384-3Ej4TDqbNzqWPn3eLwhkSbIUExp8NPgKnPJiW82whau/NdmSK71EF3VnT9lR9+oB /languages/smali.min.js
sha384-Gfgoqdc5pKlbMc4bjTwi90h5WAjklb5wf88fYB2TYfcbHU5sWbu/6wB09eGIEOQQ /languages/xml.js
sha384-HFTcfbYGG1YmjsJDsgCUWLFDlHQwRWAEuw0K3zr74KjGcofLgK3KQ/njZtdYa/K+ /languages/xml.min.js
sha384-KrQ2RGktVAkU2TcrTzhHXNca5FVp2Q00A4xP02RALofbQgVGtS98yhLbU7IIniCd /languages/yaml.js
sha384-H/ryvYuTCbjrBCVjy/WO1PNfwS1hYkQFwDbIWOs1bl+h4vO3JNhjIUFZztyo7mkL /languages/yaml.min.js
sha384-1Xt4E0Y9mGunmdQbZYmsMdOj+iuhN7uKABHZGT9ZKWkuS0AjfRFSaOcN1/F3bTpY /highlight.js
sha384-VtwjcjRm9G9RnLtjqFqd0/ei8SRtRUbgZIOIhZ7PiiiypM2WlhB6j7//5jSJDDxf /highlight.min.js
```

