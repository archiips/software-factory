import QtQuick
import QtQuick3D

Node {
    id: kit
    required property bool night
    component Paint: PrincipledMaterial {
        roughness: 0.4
        specularAmount: 0.5
    }
    component Light3D: PrincipledMaterial { lighting: PrincipledMaterial.NoLighting }
    component Vinyl: Paint {
        emissiveFactor: Qt.vector3d(baseColor.r, baseColor.g, baseColor.b).times(kit.night ? 0.04 : 0.05)
    }
    property list<Material> paints: [
        Vinyl { baseColor: "#ffa42e" },
        Vinyl { baseColor: "#2cc592" },
        Vinyl { baseColor: "#9586ff" },
        Vinyl { baseColor: "#ff5d72" },
        Vinyl { baseColor: "#b4bfcd" },
        Vinyl { baseColor: "#66b4ff" }
    ]
    property list<Material> glows: [
        Light3D { baseColor: "#9ff6ff" },
        Light3D { baseColor: "#9ff6ff" },
        Light3D { baseColor: "#9ff6ff" },
        Light3D { baseColor: "#ffb3b3" },
        Light3D { baseColor: "#5d6b80" },
        Light3D { baseColor: "#3c485a" }
    ]
    readonly property Material rubber: Paint { baseColor: "#262c38"; roughness: 0.55 }
    readonly property Material glass: Paint { baseColor: "#05070c"; roughness: 0.16 }
    readonly property Material white: Paint { baseColor: kit.night ? "#c3cad6" : "#e4e9f1"; roughness: 0.3 }
    readonly property Material graphite: Paint { baseColor: "#343c4a"; roughness: 0.3 }
    readonly property Material oak: Paint { baseColor: "#d9b48a"; roughness: 0.5 }
}
