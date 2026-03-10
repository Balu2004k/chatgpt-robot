/*
 * FACES.H
 * Eye Animation Patterns and Expressions
 * 
 * This file defines various eye expressions and animation sequences
 * that can be displayed on the dual OLED screens.
 * 
 * Each expression is defined as a pattern that the display manager
 * can render. Future expansion could include custom bitmap animations.
 */

#ifndef FACES_H
#define FACES_H

#include <Arduino.h>

// ============================================================================
// EXPRESSION DEFINITIONS
// ============================================================================

// Expression types enum
enum FaceExpression {
    FACE_NEUTRAL,
    FACE_HAPPY,
    FACE_SAD,
    FACE_THINKING,
    FACE_SURPRISED,
    FACE_ANGRY,
    FACE_SLEEPY,
    FACE_CLOSED,
    FACE_WINK_LEFT,
    FACE_WINK_RIGHT,
    FACE_LOVE,
    FACE_CONFUSED,
    FACE_EXCITED
};

// ============================================================================
// FACE MANAGER CLASS
// ============================================================================

class FaceManager {
private:
    FaceExpression currentFace;
    unsigned long expressionStartTime;
    bool isAnimating;
    int animationFrame;

public:
    FaceManager() {
        currentFace = FACE_NEUTRAL;
        expressionStartTime = 0;
        isAnimating = false;
        animationFrame = 0;
    }

    // ========================================================================
    // EXPRESSION CONTROL
    // ========================================================================

    void setExpression(FaceExpression face) {
        currentFace = face;
        expressionStartTime = millis();
        isAnimating = false;
        animationFrame = 0;
    }

    FaceExpression getCurrentExpression() {
        return currentFace;
    }

    // Convert expression enum to string
    String getExpressionName(FaceExpression face) {
        switch(face) {
            case FACE_NEUTRAL:    return "neutral";
            case FACE_HAPPY:      return "happy";
            case FACE_SAD:        return "sad";
            case FACE_THINKING:   return "thinking";
            case FACE_SURPRISED:  return "surprised";
            case FACE_ANGRY:      return "angry";
            case FACE_SLEEPY:     return "sleepy";
            case FACE_CLOSED:     return "closed";
            case FACE_WINK_LEFT:  return "wink_left";
            case FACE_WINK_RIGHT: return "wink_right";
            case FACE_LOVE:       return "love";
            case FACE_CONFUSED:   return "confused";
            case FACE_EXCITED:    return "excited";
            default:              return "neutral";
        }
    }

    // Convert string to expression enum
    FaceExpression stringToExpression(String name) {
        name.toLowerCase();
        
        if(name.indexOf("happy") >= 0 || name.indexOf("smile") >= 0)
            return FACE_HAPPY;
        if(name.indexOf("sad") >= 0 || name.indexOf("unhappy") >= 0)
            return FACE_SAD;
        if(name.indexOf("think") >= 0 || name.indexOf("load") >= 0)
            return FACE_THINKING;
        if(name.indexOf("surprise") >= 0 || name.indexOf("wow") >= 0)
            return FACE_SURPRISED;
        if(name.indexOf("angry") >= 0 || name.indexOf("mad") >= 0)
            return FACE_ANGRY;
        if(name.indexOf("sleep") >= 0 || name.indexOf("tired") >= 0)
            return FACE_SLEEPY;
        if(name.indexOf("love") >= 0 || name.indexOf("heart") >= 0)
            return FACE_LOVE;
        if(name.indexOf("confuse") >= 0)
            return FACE_CONFUSED;
        if(name.indexOf("excite") >= 0)
            return FACE_EXCITED;
        
        return FACE_NEUTRAL;
    }

    // ========================================================================
    // STATE-BASED EXPRESSIONS (Map robot states to faces)
    // ========================================================================

    FaceExpression getExpressionForState(String stateName) {
        stateName.toLowerCase();
        
        if(stateName == "idle")
            return FACE_NEUTRAL;
        if(stateName == "listening")
            return FACE_SURPRISED;
        if(stateName == "thinking" || stateName == "uploading" || stateName == "downloading")
            return FACE_THINKING;
        if(stateName == "speaking")
            return FACE_HAPPY;
        if(stateName == "moving")
            return FACE_EXCITED;
        if(stateName == "obstacle_detected")
            return FACE_SURPRISED;
        if(stateName == "error")
            return FACE_SAD;
        if(stateName == "low_battery")
            return FACE_SLEEPY;
        
        return FACE_NEUTRAL;
    }

    // ========================================================================
    // ANIMATION SEQUENCES
    // ========================================================================

    // Blink animation sequence
    void animateBlink() {
        // This would be called repeatedly to create animation
        isAnimating = true;
        
        switch(animationFrame) {
            case 0:
                setExpression(currentFace);
                break;
            case 1:
                setExpression(FACE_SLEEPY);
                break;
            case 2:
                setExpression(FACE_CLOSED);
                break;
            case 3:
                setExpression(FACE_SLEEPY);
                break;
            case 4:
                setExpression(currentFace);
                isAnimating = false;
                animationFrame = -1;
                break;
        }
        
        animationFrame++;
    }

    // Look around animation
    void animateLookAround() {
        isAnimating = true;
        
        // This would cycle through different eye positions
        // Implementation would depend on having eye position variants
        
        if(animationFrame >= 8) {
            isAnimating = false;
            animationFrame = 0;
            setExpression(FACE_NEUTRAL);
        } else {
            animationFrame++;
        }
    }

    // ========================================================================
    // EMOTION MAPPING (AI response to expression)
    // ========================================================================

    // Analyze AI response text and suggest appropriate expression
    FaceExpression getExpressionFromText(String text) {
        text.toLowerCase();
        
        // Check for emotional keywords
        if(text.indexOf("happy") >= 0 || text.indexOf("great") >= 0 || 
           text.indexOf("wonderful") >= 0 || text.indexOf("excellent") >= 0)
            return FACE_HAPPY;
        
        if(text.indexOf("sad") >= 0 || text.indexOf("sorry") >= 0 || 
           text.indexOf("unfortunately") >= 0)
            return FACE_SAD;
        
        if(text.indexOf("think") >= 0 || text.indexOf("consider") >= 0 || 
           text.indexOf("perhaps") >= 0)
            return FACE_THINKING;
        
        if(text.indexOf("wow") >= 0 || text.indexOf("amazing") >= 0 || 
           text.indexOf("incredible") >= 0 || text.indexOf("!") >= 0)
            return FACE_SURPRISED;
        
        if(text.indexOf("angry") >= 0 || text.indexOf("annoyed") >= 0)
            return FACE_ANGRY;
        
        if(text.indexOf("love") >= 0 || text.indexOf("adore") >= 0)
            return FACE_LOVE;
        
        if(text.indexOf("confuse") >= 0 || text.indexOf("unclear") >= 0 || 
           text.indexOf("don't understand") >= 0)
            return FACE_CONFUSED;
        
        if(text.indexOf("excite") >= 0 || text.indexOf("can't wait") >= 0)
            return FACE_EXCITED;
        
        return FACE_NEUTRAL;
    }

    // ========================================================================
    // RANDOM EXPRESSIONS (for idle behavior)
    // ========================================================================

    FaceExpression getRandomExpression() {
        int rand = random(0, 13);
        return (FaceExpression)rand;
    }

    FaceExpression getRandomIdleExpression() {
        // Only gentle expressions for idle state
        int rand = random(0, 4);
        switch(rand) {
            case 0: return FACE_NEUTRAL;
            case 1: return FACE_HAPPY;
            case 2: return FACE_SLEEPY;
            case 3: return FACE_THINKING;
            default: return FACE_NEUTRAL;
        }
    }

    // ========================================================================
    // UTILITY
    // ========================================================================

    unsigned long getExpressionDuration() {
        return millis() - expressionStartTime;
    }

    bool getIsAnimating() {
        return isAnimating;
    }

    void resetAnimation() {
        isAnimating = false;
        animationFrame = 0;
    }
};

// ============================================================================
// PREDEFINED ANIMATION SEQUENCES
// ============================================================================

// Structure for animation sequences
struct AnimationSequence {
    FaceExpression* frames;
    int frameCount;
    int frameDelay; // ms between frames
};

// Startup animation
FaceExpression startupFrames[] = {
    FACE_CLOSED, FACE_SLEEPY, FACE_NEUTRAL, FACE_SURPRISED, FACE_HAPPY
};
AnimationSequence startupAnimation = {startupFrames, 5, 300};

// Thinking animation (loop)
FaceExpression thinkingFrames[] = {
    FACE_THINKING, FACE_NEUTRAL, FACE_THINKING, FACE_NEUTRAL
};
AnimationSequence thinkingAnimation = {thinkingFrames, 4, 500};

// Happy animation
FaceExpression happyFrames[] = {
    FACE_NEUTRAL, FACE_HAPPY, FACE_EXCITED, FACE_HAPPY
};
AnimationSequence happyAnimation = {happyFrames, 4, 200};

// Confused animation
FaceExpression confusedFrames[] = {
    FACE_NEUTRAL, FACE_CONFUSED, FACE_THINKING, FACE_CONFUSED
};
AnimationSequence confusedAnimation = {confusedFrames, 4, 300};

#endif // FACES_H