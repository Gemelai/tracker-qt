#include <QApplication>
#include <QImage>
#include <QPainter>
#include <QFont>
#include <QFontMetrics>
#include <QElapsedTimer>
#include <QFile>
#include <QTextStream>
#include <iostream>
#include <vector>
#include <string>

// Simulate the draw commands our Rust library would emit
struct DrawCmd {
    enum Type { Text, Rect } type;
    int x, y, w, h;
    float size;
    int gray;
    std::string text;
};

// Parse markdown into draw commands (simplified — mirrors our Rust renderer logic)
std::vector<DrawCmd> layout_preview(const std::string& content, int width, int height) {
    std::vector<DrawCmd> cmds;
    int margin = 6;
    int y = margin;
    int x = margin;
    int max_x = width - margin;
    int headings_rendered = 0;
    bool minimap_mode = false;

    // Very simple line-by-line parser for benchmarking purposes
    std::istringstream stream(content);
    std::string line;

    while (std::getline(stream, line) && y < height - margin) {
        if (line.empty()) {
            y += minimap_mode ? 2 : 4;
            continue;
        }

        // Heading
        int heading_level = 0;
        size_t i = 0;
        while (i < line.size() && line[i] == '#') { heading_level++; i++; }
        if (heading_level > 0 && i < line.size() && line[i] == ' ') {
            std::string heading_text = line.substr(i + 1);

            if (!minimap_mode && headings_rendered < 3) {
                // Legible heading
                float size = 14.0f + (3 - std::min(heading_level, 3)) * 2.0f;
                cmds.push_back({DrawCmd::Text, x, y, 0, 0, size, 0, heading_text});
                y += (int)size + 4;
            } else {
                if (!minimap_mode) minimap_mode = true;
                // Bold bar
                int thickness = heading_level <= 2 ? 3 : 2;
                int gray = heading_level <= 1 ? 40 : 80;
                cmds.push_back({DrawCmd::Rect, margin, y, max_x - margin, thickness, 0, gray, {}});
                y += thickness + 2;
            }
            headings_rendered++;
            x = margin;
            continue;
        }

        // Code block
        if (line.substr(0, 3) == "```") {
            if (minimap_mode) {
                cmds.push_back({DrawCmd::Rect, margin + 8, y, max_x - margin - 12, 12, 0, 230, {}});
                y += 14;
            } else {
                // Skip until closing fence
                while (std::getline(stream, line) && line.substr(0, 3) != "```") {
                    if (y >= height - margin) break;
                    cmds.push_back({DrawCmd::Text, x + 8, y, 0, 0, 9.0f, 0, line});
                    y += 11;
                }
                y += 4;
            }
            continue;
        }

        // List item
        if (line.size() > 2 && line[0] == '-' && line[1] == ' ') {
            if (minimap_mode) {
                float frac = std::min((float)line.size() / 60.0f, 1.0f);
                int bar_w = (int)((max_x - margin - 12) * frac);
                cmds.push_back({DrawCmd::Rect, margin + 12, y, std::max(bar_w, 1), 1, 0, 160, {}});
                y += 2;
            } else {
                cmds.push_back({DrawCmd::Text, x + 12, y, 0, 0, 10.0f, 0, line.substr(2)});
                y += 12;
            }
            continue;
        }

        // Regular paragraph line
        if (minimap_mode) {
            float frac = std::min((float)line.size() / 80.0f, 1.0f);
            int bar_w = (int)((max_x - margin) * frac);
            cmds.push_back({DrawCmd::Rect, margin, y, std::max(bar_w, 1), 1, 0, 140, {}});
            y += 2;
        } else {
            cmds.push_back({DrawCmd::Text, x, y, 0, 0, 10.0f, 0, line});
            y += 12;
        }
    }

    return cmds;
}

struct BenchResult {
    std::string file;
    int size_bytes;
    double layout_us;
    double paint_qimage_us;  // paint draw commands into QImage (offscreen)
    double paint_cold_us;    // first paint (font cache cold for this size combo)
    int cmd_count;
};

void execute_cmds(QPainter& painter, const std::vector<DrawCmd>& cmds) {
    for (const auto& cmd : cmds) {
        if (cmd.type == DrawCmd::Text) {
            painter.setFont(QFont("DejaVu Sans Mono", (int)(cmd.size * 0.75)));
            painter.setPen(Qt::black);
            painter.drawText(cmd.x, cmd.y + (int)cmd.size, QString::fromStdString(cmd.text));
        } else {
            painter.fillRect(cmd.x, cmd.y, cmd.w, cmd.h, QColor(cmd.gray, cmd.gray, cmd.gray));
        }
    }
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // Test files — paths relative to the workspace root.
    // Run this benchmark from the workspace root, or set MDREAD_TESTDATA to override.
    std::string testdata = []() -> std::string {
        const char* env = std::getenv("MDREAD_TESTDATA");
        return env ? env : (std::string(MDREAD_SOURCE_DIR) + "/testdata");
    }();
    std::vector<std::string> files = {
        testdata + "/tiny.md",
        testdata + "/readme.md",
        testdata + "/philosophy.md",
        testdata + "/large.md",
        testdata + "/huge.md",
    };

    int width = 314, height = 187;
    int iterations = 100;

    std::cout << "file\tsize_bytes\tcmd_count\tlayout_us\tpaint_cold_us\tpaint_warm_us" << std::endl;

    for (const auto& filepath : files) {
        QFile f(QString::fromStdString(filepath));
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            std::cerr << "Cannot open: " << filepath << std::endl;
            continue;
        }
        std::string content = f.readAll().toStdString();
        f.close();

        std::string name = filepath.substr(filepath.rfind('/') + 1);
        int size_bytes = content.size();

        // Benchmark layout (generating draw commands)
        QElapsedTimer timer;
        timer.start();
        std::vector<DrawCmd> cmds;
        for (int i = 0; i < iterations; i++) {
            cmds = layout_preview(content, width, height);
        }
        double layout_us = timer.nsecsElapsed() / 1000.0 / iterations;

        // Cold paint (first paint, font cache not primed for these sizes)
        {
            QImage img(width, height, QImage::Format_Grayscale8);
            img.fill(255);
            QPainter painter(&img);
            timer.restart();
            execute_cmds(painter, cmds);
            painter.end();
            double cold_us = timer.nsecsElapsed() / 1000.0;

            // Warm paint (font cache primed)
            timer.restart();
            for (int i = 0; i < iterations; i++) {
                QImage img2(width, height, QImage::Format_Grayscale8);
                img2.fill(255);
                QPainter painter2(&img2);
                execute_cmds(painter2, cmds);
                painter2.end();
            }
            double warm_us = timer.nsecsElapsed() / 1000.0 / iterations;

            std::cout << name << "\t" << size_bytes << "\t" << cmds.size()
                      << "\t" << layout_us << "\t" << cold_us << "\t" << warm_us << std::endl;
        }
    }

    return 0;
}
