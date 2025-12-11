
// Simple Texture Image Loader & Renderer
// Author: Yi Kangrui <yikangrui@pku.edu.cn>

#pragma once

#include <iostream>

#include <vector>
#include <sstream>
#include <stdexcept>
#include <string>
#include <map>

#include "gl_env.h"

#include <stb_image.h>

// For EXR file support
#ifdef USE_TINYEXR
#include <tinyexr.h>
#endif

namespace TextureImage {
    class Texture {
    public:
        typedef std::map<std::string, Texture *> Name2Texture;
        static Name2Texture allTexture;
        static Texture error;

    private:
        bool available;
        std::string name;
        std::string filename;
        int width;
        int height;
        int channels;
        GLuint tex;

        // Forbid calling any constructor outside
        Texture(const Texture &_copy)
                : Texture() {}

        Texture()
                : available(false), name(), filename(), width(0), height(0), channels(0), tex(0) {}

        virtual ~Texture() { clear(); }

    public:
        void clear() {
            available = false;
            name = std::string();
            filename = std::string();
            glDeleteTextures(1, &tex);
            tex = 0;
        }

        static std::string testAllSuffix(std::string no_suffix_name) {
            const int support_suffix_num = 4;
            const std::string support_suffix[support_suffix_num] = {
                    ".bmp",
                    ".jpg",
                    ".png",
                    ".tga"
            };

            for (int i = 0; i < support_suffix_num; i++) {
                std::string try_filename = no_suffix_name + support_suffix[i];
                FILE *ftest = fopen(try_filename.c_str(), "r");
                if (ftest) {
                    fclose(ftest);
                    return try_filename;
                }
            }
            return std::string();
        }

        static Texture &loadTexture(std::string _name, std::string _filename = std::string()) {
            GLenum gl_error_code = GL_NO_ERROR;
            if ((gl_error_code = glGetError()) != GL_NO_ERROR) {
                const GLubyte *errString = glewGetErrorString(gl_error_code);
                std::cout << "ERROR before loadTexture():" << std::endl;
                std::cout << errString << std::endl;
            }
            std::cout << _name << "<>" << _filename << std::endl;
            if (_filename.empty() || _filename == "") {
                _filename = testAllSuffix(_name);
                if (_filename.empty()) return error;
            }
            FILE *fi = fopen(_filename.c_str(), "r");
            if (fi == NULL) return error;
            fclose(fi);

            std::pair<Name2Texture::iterator, bool> insertion =
                    allTexture.insert(Name2Texture::value_type(_name, new Texture()));
            Texture &target = *(insertion.first->second);
            if (!insertion.second) {
                if (target.filename == _filename && target.available) {
                    return target;
                } else {
                    target.clear();
                }
            }

            target.name = _name;
            target.filename = _filename;

            stbi_set_flip_vertically_on_load(true);
            int channels;
            unsigned char *data =
                    stbi_load(_filename.c_str(), &target.width, &target.height, &channels, 0);
            if (!data) {
                return error;
            }

            GLenum format = GL_RGBA;
            if (channels == 1) {
                format = GL_R;
            }
            if (channels == 2) {
                format = GL_RG;
            }
            if (channels == 3) {
                format = GL_RGB;
            }

            glGenTextures(1, &target.tex);
            glBindTexture(GL_TEXTURE_2D, target.tex);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, target.width, target.height,
                         0, format, GL_UNSIGNED_BYTE, data);
            glGenerateMipmap(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, 0);

            stbi_image_free(data);

            if ((gl_error_code = glGetError()) != GL_NO_ERROR) {
                const GLubyte *errString = glewGetErrorString(gl_error_code);
                std::cout << "ERROR in loadTexture():" << std::endl;
                std::cout << errString << std::endl;
                return error;
            }

            target.available = true;
            return target;
        }

        static bool unloadTexture(std::string _name) {
            return allTexture.erase(_name) != 0;
        }

        static Texture &getTexture(const std::string &_name) {
            Name2Texture::iterator find_result = allTexture.find(_name);
            if (find_result == allTexture.end()) return error;
            return *(find_result->second);
        }

        bool bind(GLenum textureChannel) const {
            if (!available) return false;
            glActiveTexture(GL_TEXTURE0 + textureChannel);
            glBindTexture(GL_TEXTURE_2D, tex);
            return true;
        }

        // Load HDR texture (supports .exr and .hdr files)
        static Texture &loadHDRTexture(std::string _name, std::string _filename) {
            GLenum gl_error_code = GL_NO_ERROR;
            if ((gl_error_code = glGetError()) != GL_NO_ERROR) {
                const GLubyte *errString = glewGetErrorString(gl_error_code);
                std::cout << "ERROR before loadHDRTexture():" << std::endl;
                std::cout << errString << std::endl;
            }
            std::cout << _name << "<>" << _filename << std::endl;
            std::cout << "Attempting to load HDR texture from: " << _filename << std::endl;

            FILE *fi = fopen(_filename.c_str(), "r");
            if (fi == NULL) return error;
            fclose(fi);

            std::pair<Name2Texture::iterator, bool> insertion =
                    allTexture.insert(Name2Texture::value_type(_name, new Texture()));
            Texture &target = *(insertion.first->second);
            if (!insertion.second) {
                if (target.filename == _filename && target.available) {
                    return target;
                } else {
                    target.clear();
                }
            }

            target.name = _name;
            target.filename = _filename;

            // Check file extension, use TinyEXR for .exr, STB for .hdr
            std::string ext = _filename.substr(_filename.find_last_of(".") + 1);
            if (ext == "exr") {
#ifdef USE_TINYEXR
                // Use TinyEXR to load EXR file
                float *data = nullptr;
                int width, height;
                const char *err = nullptr;

                int ret = LoadEXR(&data, &width, &height, _filename.c_str(), &err);
                if (ret != TINYEXR_SUCCESS) {
                    std::cout << "Failed to load EXR image data for " << _name << ": " << err << std::endl;
                    if (err) FreeEXRErrorMessage(err);
                    target.available = false;
                    return error;
                }

                target.width = width;
                target.height = height;
                target.channels = 4; // EXR is usually RGBA
                std::cout << "Loaded HDR texture " << _name << " with " << target.channels << " channels, size " << target.width << "x" << target.height << std::endl;

                // Create OpenGL texture
                glGenTextures(1, &target.tex);
                glBindTexture(GL_TEXTURE_2D, target.tex);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, target.width, target.height, 0, GL_RGBA, GL_FLOAT, data);
                glBindTexture(GL_TEXTURE_2D, 0);

                free(data);
#else
                std::cout << "EXR file support requires tinyexr library. Please add tinyexr.h to the project and define USE_TINYEXR." << std::endl;
                target.available = false;
                return error;
#endif
            } else {
                // Use STB to load HDR image data (.hdr format)
                stbi_set_flip_vertically_on_load(true);
                int channels;
                float *data = stbi_loadf(_filename.c_str(), &target.width, &target.height, &channels, 0);
                if (!data) {
                    std::cout << "Failed to load HDR image data for " << _name << std::endl;
                    return error;
                }
                std::cout << "Loaded HDR texture " << _name << " with " << channels << " channels, size " << target.width << "x" << target.height << std::endl;

                target.channels = channels;

                // Create OpenGL texture
                glGenTextures(1, &target.tex);
                glBindTexture(GL_TEXTURE_2D, target.tex);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

                // Determine OpenGL format based on channels (HDR uses float format)
                GLenum format = GL_RGBA;
                GLenum internalFormat = GL_RGBA32F;
                if (channels == 1) {
                    format = GL_RED;
                    internalFormat = GL_R32F;
                }
                if (channels == 3) {
                    format = GL_RGB;
                    internalFormat = GL_RGB32F;
                }

                glTexImage2D(GL_TEXTURE_2D, 0, internalFormat, target.width, target.height, 0, format, GL_FLOAT, data);
                glBindTexture(GL_TEXTURE_2D, 0);

                stbi_image_free(data);
            }

            // Check OpenGL errors
            if ((gl_error_code = glGetError()) != GL_NO_ERROR) {
                const GLubyte *errString = glewGetErrorString(gl_error_code);
                std::cout << "ERROR in loadHDRTexture() for " << _name << ":" << std::endl;
                std::cout << "Error code: " << gl_error_code << ", " << errString << std::endl;
                return error;
            }

            target.available = true;
            return target;
        }
    };

    Texture::Name2Texture Texture::allTexture;
    Texture Texture::error;
}