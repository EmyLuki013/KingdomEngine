#include "KingdomEngine/Renderer/OpenGL/Framebuffer.h"
#include "KingdomEngine/Core/Log.h"
#include "KingdomEngine/Renderer/Renderer.h"

namespace KE
{
    Framebuffer::Framebuffer()
        : FBO(0)
        , RBO(0)
        , rectVAO(0)
        , rectVBO(0)
        , framebufferTexture(0)
        , width(0)
        , height(0)
    {
    }

    void Framebuffer::Create(int width, int height)
    {
        this->width = width;
        this->height = height;
        const bool hasFramebufferSupport = glad_glBindFramebuffer && glad_glGenFramebuffers &&
            glad_glDeleteFramebuffers && glad_glCheckFramebufferStatus && glad_glFramebufferTexture2D &&
            glad_glIsFramebuffer &&
            glad_glBindRenderbuffer && glad_glDeleteRenderbuffers && glad_glGenRenderbuffers &&
            glad_glRenderbufferStorage && glad_glFramebufferRenderbuffer;
        const bool hasVertexArraySupport = glad_glBindVertexArray && glad_glDeleteVertexArrays &&
            glad_glGenVertexArrays;
        if (!hasFramebufferSupport)
        {
            LOG_ERROR("Framebuffer objects are unavailable; rendering directly to the window");
            return;
        }

        float rectangleVertices[] =
        {
            // Coords    // texCoords
            1.0f, -1.0f,  1.0f, 0.0f,
            -1.0f, -1.0f,  0.0f, 0.0f,
            -1.0f,  1.0f,  0.0f, 1.0f,

            1.0f,  1.0f,  1.0f, 1.0f,
            1.0f, -1.0f,  1.0f, 0.0f,
            -1.0f,  1.0f,  0.0f, 1.0f
        };

        //prepare framebuffer rectangle VBO and VAO
        if (hasVertexArraySupport)
            glGenVertexArrays(1, &rectVAO);
        glGenBuffers(1, &rectVBO);
        if (hasVertexArraySupport)
            glBindVertexArray(rectVAO);
        glBindBuffer(GL_ARRAY_BUFFER, rectVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(rectangleVertices), &rectangleVertices, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

        //create Frame Buffer Object
        glGenFramebuffers(1, &FBO);
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);

        //create Framebuffer Texture
        glGenTextures(1, &framebufferTexture);
        glBindTexture(GL_TEXTURE_2D, framebufferTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); //prevents edge bleeding
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); //prevents edge bleeding
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, framebufferTexture, 0);

        //create Render Buffer Object
        glGenRenderbuffers(1, &RBO);
        glBindRenderbuffer(GL_RENDERBUFFER, RBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);

        //error checking framebuffer
        auto fboStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (fboStatus != GL_FRAMEBUFFER_COMPLETE)
            LOG_ERROR("Framebuffer error: " + std::to_string(fboStatus));
        LOG_INFO("Framebuffer created: id=" + std::to_string(FBO) +
            ", texture_id=" + std::to_string(framebufferTexture) +
            ", size=" + std::to_string(width) + "x" + std::to_string(height) +
            ", status=" + std::to_string(fboStatus));
        glBindRenderbuffer(GL_RENDERBUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);
        if (hasVertexArraySupport)
            glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        Renderer::LogOpenGLErrors("framebuffer creation");
    }

    void Framebuffer::Resize(int width, int height)
    {
        if (width <= 0 || height <= 0 || (this->width == width && this->height == height))
            return;
        if (FBO == 0 || framebufferTexture == 0 || RBO == 0)
        {
            LOG_ERROR("Cannot resize an uninitialized framebuffer");
            return;
        }

        GLint previousFramebuffer = 0;
        GLint previousRenderbuffer = 0;
        GLint previousActiveTexture = 0;
        GLint previousTexture = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
        glGetIntegerv(GL_RENDERBUFFER_BINDING, &previousRenderbuffer);
        glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
        glActiveTexture(GL_TEXTURE0);
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);

        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
        glBindTexture(GL_TEXTURE_2D, framebufferTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
        glBindRenderbuffer(GL_RENDERBUFFER, RBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, RBO);

        glBindRenderbuffer(GL_RENDERBUFFER, static_cast<GLuint>(previousRenderbuffer));
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture));
        glActiveTexture(static_cast<GLenum>(previousActiveTexture));
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        this->width = width;
        this->height = height;
        LOG_INFO("Framebuffer resized: id=" + std::to_string(FBO) +
            ", texture_id=" + std::to_string(framebufferTexture) +
            ", size=" + std::to_string(width) + "x" + std::to_string(height));
        LogStatus("resize");
        Renderer::LogOpenGLErrors("framebuffer resize");
    }

    void Framebuffer::Bind()
    {
        if (glad_glBindFramebuffer && FBO != 0)
            glBindFramebuffer(GL_FRAMEBUFFER, FBO);
        glViewport(0, 0, width, height);
    }

    void Framebuffer::LogStatus(const std::string& reason)
    {
        if (FBO == 0)
        {
            LOG_ERROR("Framebuffer status check after " + reason + ": no framebuffer object exists");
            return;
        }

        GLint previousFramebuffer = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
        glBindFramebuffer(GL_FRAMEBUFFER, FBO);
        const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        const bool framebufferValid = glIsFramebuffer(FBO) == GL_TRUE;
        const bool textureValid = glIsTexture(framebufferTexture) == GL_TRUE;
        glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
        LOG_INFO("Framebuffer status after " + reason + ": id=" + std::to_string(FBO) +
            ", texture_id=" + std::to_string(framebufferTexture) +
            ", size=" + std::to_string(width) + "x" + std::to_string(height) +
            ", status=" + std::to_string(status) +
            ", framebuffer_valid=" + std::to_string(framebufferValid) +
            ", texture_valid=" + std::to_string(textureValid));
        Renderer::LogOpenGLErrors("framebuffer status check after " + reason);
    }

    void Framebuffer::Unbind()
    {
        if (glad_glBindFramebuffer)
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    void Framebuffer::Delete()
    {
        if (glad_glDeleteFramebuffers && FBO != 0)
            glDeleteFramebuffers(1, &FBO);
        if (glad_glDeleteRenderbuffers && RBO != 0)
            glDeleteRenderbuffers(1, &RBO);
        if (glad_glDeleteVertexArrays && rectVAO != 0)
            glDeleteVertexArrays(1, &rectVAO);
        glDeleteBuffers(1, &rectVBO);
        glDeleteTextures(1, &framebufferTexture);
        FBO = 0;
        RBO = 0;
        rectVAO = 0;
        rectVBO = 0;
        framebufferTexture = 0;
        width = 0;
        height = 0;
    }

    void Framebuffer::Draw(int width, int height)
    {
        if (framebufferTexture == 0)
            return;

        glViewport(0, 0, width, height);
        if (glad_glBindVertexArray && glad_glGenVertexArrays && glad_glDeleteVertexArrays)
        {
            glBindVertexArray(rectVAO);
        }
        else
        {
            glBindBuffer(GL_ARRAY_BUFFER, rectVBO);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
            glEnableVertexAttribArray(1);
            glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
                reinterpret_cast<void*>(2 * sizeof(float)));
        }
        glDisable(GL_DEPTH_TEST);
        glBindTexture(GL_TEXTURE_2D, framebufferTexture);
        glDrawArrays(GL_TRIANGLES, 0, 6);
		
		glUseProgram(0);
		if (glad_glBindVertexArray) glBindVertexArray(0);
		glBindBuffer(GL_ARRAY_BUFFER, 0);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, 0);
    }
}
