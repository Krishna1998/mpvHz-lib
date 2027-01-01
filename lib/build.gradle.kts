import java.io.FileInputStream
import java.util.Properties

plugins {
    id("com.android.library")
    id("maven-publish")
}

val mpvVariant = (findProperty("mpvVariant") as String?)?.takeIf { it.isNotBlank() } ?: "standard"
val mpvVersion = (findProperty("mpvVersion") as String?)?.takeIf { it.isNotBlank() } ?: "1.0.0"
val mpvMinSdk = (findProperty("mpvMinSdk") as String?)?.toIntOrNull()
    ?: if (mpvVariant == "standard") 28 else 24
val artifactName = if (mpvVariant == "standard") "mpvhzlib" else "mpvhzlib-no-vulkan"
val aarFileName = if (mpvVariant == "standard") {
    "mpvHz-lib-$mpvVersion.aar"
} else {
    "mpvHz-lib-no-vulkan-$mpvVersion.aar"
}

val ndkProps = Properties().apply {
    val file = rootProject.file("ndk.properties")
    if (file.isFile) FileInputStream(file).use { load(it) }
}

android {
    namespace = "is.xyz.mpv"
    compileSdk = 36

    defaultConfig {
        minSdk = mpvMinSdk
        consumerProguardFiles("consumer-rules.pro")

        ndkVersion = ndkProps.getProperty("ndkVersion", "")
        val ndkRoot = ndkProps.getProperty("ndkRoot", "")
        if (ndkRoot.isNotBlank()) {
            ndkPath = ndkRoot
        }
    }

    // Avoid sourceSets["main"] in AGP 9.2.x (Issue #550220873 ClassCastException);
    // mpv-lib.sh stages stripped .so files into the default src/main/jniLibs/ directory.
    buildFeatures {
        buildConfig = true
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
    }

    publishing {
        singleVariant("release") {
            withSourcesJar()
        }
    }
}

dependencies {
    implementation("androidx.core:core-ktx:1.15.0")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-android:1.10.2")
}

val exportReleaseAar by tasks.registering(Copy::class) {
    mustRunAfter("assembleRelease")
    from(layout.buildDirectory.file("outputs/aar/lib-release.aar"))
    into(layout.buildDirectory.dir("outputs/aar"))
    rename { aarFileName }
}

afterEvaluate {
    tasks.named("assembleRelease") {
        finalizedBy(exportReleaseAar)
    }

    publishing {
        publications {
            register<MavenPublication>("release") {
                groupId = "io.github.krishna1998.mpvhzlib"
                artifactId = artifactName
                version = mpvVersion
                from(components["release"])
            }
        }
    }
}
