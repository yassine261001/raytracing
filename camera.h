#ifndef CAMERA_H
#define CAMERA_H

#include "hittable.h"
#include "material.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>

class camera {
  public:
    double aspect_ratio = 1.0;
    int image_width = 100;
    int samples_per_pixel = 10;
    int max_depth = 10;

    double vfov = 90; // vertical field of view
    point3 lookfrom = point3(0,0,0); // where camera is looking from
    point3 lookat = point3(0,0,-1); // what camera is looking at
    vec3 vup = vec3(0,1,0); // relative up direction

    double defocus_angle = 0;
    double focus_dist = 10;

    int threads = 0; // render threads; 0 = one per hardware thread

    void render(const hittable& world) {
        initialize();

        // each pixel is written by exactly one thread into its own slot, so no locking is needed.
        std::vector<color> framebuffer(size_t(image_width) * image_height);

        std::atomic<int> next_row{0};       // next scanline nobody has claimed yet
        std::atomic<int> rows_done{0};      // for the progress display
        std::mutex log_mutex;               // keeps progress lines from interleaving

        auto worker = [&]() {
            // threads take rows one at a time, so a thread stuck on a slow row (glass,
            // lots of bounces) doesn't hold up the others.
            for (int j = next_row++; j < image_height; j = next_row++) {
                seed_random(static_cast<unsigned int>(j));
                for (int i = 0; i < image_width; i++) {
                    color pixel_color(0,0,0);
                    for (int sample = 0; sample < samples_per_pixel; sample++) {
                        ray r = get_ray(i, j);
                        pixel_color += ray_color(r, max_depth, world);
                    }
                    framebuffer[size_t(j) * image_width + i] = pixel_samples_scale * pixel_color;
                }

                int remaining = image_height - (++rows_done);
                std::lock_guard<std::mutex> lock(log_mutex);
                std::clog << "\rScanlines remaining: " << remaining << ' ' << std::flush;
            }
        };

        int thread_count = (threads > 0) ? threads : int(std::thread::hardware_concurrency());
        thread_count = std::max(1, std::min(thread_count, image_height));
        std::clog << "Rendering with " << thread_count << " threads\n";

        std::vector<std::thread> pool;
        for (int t = 0; t < thread_count; t++) {
            pool.emplace_back(worker);
        }
        for (auto& th : pool) {
            th.join();  // join also makes every framebuffer write visible to this thread
        }

        // write the image only after all threads finished, in normal scanline order.
        std::cout << "P3\n" << image_width << ' ' << image_height << "\n255\n";
        for (const auto& pixel_color : framebuffer) {
            write_color(std::cout, pixel_color);
        }

        std::clog << "\rDone.                 \n";
    }

  private:
    int image_height;   // rendered image height
    point3 center;         // camera center
    point3 pixel00_loc;    // location of pixel 0, 0
    vec3 pixel_delta_u;  // offset to pixel on the right
    vec3 pixel_delta_v;  // offset to pixel below
    double pixel_samples_scale; // color scale factor
    vec3 u,v,w;
    vec3 defocus_disk_u;
    vec3 defocus_disk_v;


    void initialize() {
        image_height = int(image_width / aspect_ratio);
        image_height = (image_height < 1) ? 1 : image_height;

        pixel_samples_scale = 1.0 / samples_per_pixel;
        
        center = lookfrom;

        // determine viewport dimensions.
        auto theta = degrees_to_radians(vfov);
        auto h = std::tan(theta / 2);
        auto viewport_height = 2 * h * focus_dist;
        auto viewport_width = viewport_height * (double(image_width)/image_height);

        w = unit_vector(lookfrom - lookat);
        u = unit_vector(cross(vup, w));
        v = cross(w, u);

        // calculate vectors across horizontal and down vertical viewport edges
        vec3 viewport_u = viewport_width * u;
        vec3 viewport_v = viewport_height * -v;

        // calculate horizontal and vertical delta vectors from pixel to pixel
        pixel_delta_u = viewport_u / image_width;
        pixel_delta_v = viewport_v / image_height;

        // calculate location of the upper left pixel.
        auto viewport_upper_left = center - vec3(focus_dist * w) - viewport_u/2 - viewport_v/2;
        pixel00_loc = viewport_upper_left + 0.5 * (pixel_delta_u + pixel_delta_v);
    
        auto defocus_radius = focus_dist * std::tan(degrees_to_radians(defocus_angle / 2));
        defocus_disk_u = u * defocus_radius;
        defocus_disk_v = v * defocus_radius;
    }

    ray get_ray(int i, int j) const {
        // camera ray starting from origin
        auto offset = sample_square();
        auto pixel_sample = pixel00_loc + ((i + offset.x()) * pixel_delta_u) + ((j + offset.y()) * pixel_delta_v);
        auto ray_origin = (defocus_angle <= 0) ? center : defocus_disk_sample();
        auto ray_direction = pixel_sample - ray_origin;

        return ray(ray_origin, ray_direction);
    }

    vec3 sample_square() const {
        return vec3(random_double() - 0.5, random_double() - 0.5, 0);
    }

    point3 defocus_disk_sample() const {
        auto p = random_in_unit_disk();
        return center + (p[0] * defocus_disk_u) + (p[1] * defocus_disk_v);
    }

    color ray_color(const ray& r, int depth, const hittable& world) {
        if (depth <= 0) {
            return color(0,0,0);
        }
        
        hit_record rec;

        if (world.hit(r, interval(0.001, infinity), rec)) {
            ray scattered;
            color attenuation;
            if (rec.mat->scatter(r, rec, attenuation, scattered)) {
                return attenuation * ray_color(scattered, depth - 1, world);
            }
            return color(0,0,0);
        }

        vec3 unit_direction = unit_vector(r.direction());
        auto a = 0.5 * (unit_direction.y() + 1.0);
        return (1.0 - a) * color(1.0, 1.0, 1.0) + a*color(0.5, 0.7, 1.0);
    }
};

#endif